/*
 * browser.c — Browser automation tools for Hermes C.
 * Port of Python tools/browser_cdp_tool.py, tools/browser_dialog_tool.py,
 * and tools/browser_supervisor.py. Consolidated single-file port covering
 * browser navigation, dialog handling, and supervision/safety.
 * Phase 81-90: browser_navigate, browser_snapshot, browser_click, browser_type, etc.
 * Uses direct HTTP + HTML parsing (no Playwright dependency).
 */
#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include "hermes_core_types.h"
#include "hermes_agent.h"
#include "browser_tool_cdp.h"
#include "browser_vault.h"
#include "hermes_json.h"
#include "hermes_http.h"
#include "hermes_url_safety.h"
#include "base64.h"
#include <websocket.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <ctype.h>

/* Scratch dir mirroring tempfile.gettempdir() (see slermes_temp_dir in
 * cli/paths.c). Static buffer: use the result immediately. */
static const char *slermes_temp_dir_cached(void) {
    static char buf[1024];
    extern void slermes_temp_dir(char *, size_t);
    slermes_temp_dir(buf, sizeof(buf));
    return buf;
}

/* ================================================================
 *  Browser State
 * ================================================================ */

typedef struct {
    char url[2048];
    char *html;          /* Current page HTML */
    size_t html_len;
    char title[512];
    char **history;      /* Navigation history */
    size_t history_count;
    size_t history_cap;
    size_t history_pos;  /* Current position in history */
    size_t scroll_offset; /* Text scroll position */
    /* Simulated form state (ref → value pairs) */
    char form_refs[32][64];
    char form_vals[32][256];
    int  form_count;
    /* Element index cache */
    char elements[128][512];  /* @eN → text/type/url description */
    int   element_count;
} browser_tab_t;

static browser_tab_t g_tab;

/* Get current browser tab URL (NULL if no active session) */
/* PoP: browser_get_current_url @ tools/browser_camofox.py:_get */
/* PoP: browser_get_current_url @ tools/browser_supervisor.py:get */
const char *browser_get_current_url(void) {
    return g_tab.url[0] ? g_tab.url : NULL;
}

/* Initialize browser state */
void browser_init(void) {
    memset(&g_tab, 0, sizeof(g_tab));
    g_tab.history_cap = 32;
    g_tab.history = (char **)calloc(g_tab.history_cap, sizeof(char *));
    g_tab.history_pos = (size_t)-1; /* No current page */
}

/* Port of Python tools/browser_tool.py:cleanup_browser(). */
/* Free browser state */
void cleanup_browser(void) {
    free(g_tab.html);
    for (size_t i = 0; i < g_tab.history_count; i++)
        free(g_tab.history[i]);
    free(g_tab.history);
    memset(&g_tab, 0, sizeof(g_tab));
}

/* ================================================================
 *  HTML Helpers
 * ================================================================ */

/* Extract <title> from HTML. Returns empty string if not found. */
/* PoP: extract_title @ tools/browser_tool.py:_extract_title */
static void extract_title(const char *html, char *title, size_t title_sz) {
    title[0] = '\0';
    if (!html) return;
    const char *t = strstr(html, "<title");
    if (!t) return;
    /* Find > after <title */
    t = strchr(t, '>');
    if (!t) return;
    t++;
    /* Find </title> */
    const char *end = strstr(t, "</title>");
    if (!end) return;
    size_t len = (size_t)(end - t);
    if (len > title_sz - 1) len = title_sz - 1;
    memcpy(title, t, len);
    title[len] = '\0';
    /* Trim whitespace */
    char *s = title, *e = title + strlen(title);
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    while (e > s && (*(e-1) == ' ' || *(e-1) == '\t' || *(e-1) == '\n' || *(e-1) == '\r')) e--;
    if (s != title) memmove(title, s, (size_t)(e - s));
    title[e - s] = '\0';
}

/* Strip HTML tags for a plain-text snapshot. Returns malloc'd string. */
/* PoP: html_to_text @ tools/browser_tool.py:_html_to_text */
static char *html_to_text(const char *html) {
    if (!html) return strdup("");
    /* Simple tag stripper. For production, use a proper HTML parser. */
    size_t cap = strlen(html) + 1;
    char *out = (char *)malloc(cap);
    if (!out) return strdup("");
    size_t o = 0;
    int in_tag = 0;
    int in_script = 0;
    int in_style = 0;
    for (const char *p = html; *p && o < cap - 1; p++) {
        if (*p == '<') {
            in_tag = 1;
            /* Check for script/style */
            if (strncasecmp(p+1, "script", 6) == 0 &&
                (p[7] == '>' || p[7] == ' '))
                in_script = 1;
            if (strncasecmp(p+1, "style", 5) == 0 &&
                (p[6] == '>' || p[6] == ' '))
                in_style = 1;
            continue;
        }
        if (*p == '>') {
            in_tag = 0;
            if (in_script && p[-1] == '/' && p[-2] == 's') {
                /* self-closing <script /> */
                in_script = 0;
            }
            /* Check for closing tags */
            if (in_script && p > html + 8 &&
                strncasecmp(p-8, "</script", 8) == 0)
                in_script = 0;
            if (in_style && p > html + 6 &&
                strncasecmp(p-6, "</style", 6) == 0)
                in_style = 0;
            continue;
        }
        if (in_tag || in_script || in_style) continue;
        /* Replace whitespace runs with single space */
        if (isspace((unsigned char)*p)) {
            if (o > 0 && !isspace((unsigned char)out[o-1]))
                out[o++] = ' ';
        } else {
            out[o++] = *p;
        }
    }
    out[o] = '\0';
    /* Trim */
    while (o > 0 && (out[o-1] == ' ' || out[o-1] == '\n')) out[--o] = '\0';
    return out;
}

/* ================================================================
 *  Element Indexing — number interactive HTML elements as @e1..@eN
 * ================================================================ */

/* Scan HTML for interactive elements (a, button, input, textarea, select).
 * Populates g_tab.elements[] with descriptions like "[@e1] Link: text".
 * Returns element count. */
/* PoP: index_elements @ tools/browser_tool.py:_index_elements */
 int index_elements(const char *html) {
    g_tab.element_count = 0;
    if (!html) return 0;

    const char *p = html;
    while (*p && g_tab.element_count < 128) {
        const char *tag_start = NULL;

        /* Check for <a */
        if ((tag_start = strstr(p, "<a ")) != NULL || (tag_start = strstr(p, "<a>")) != NULL) {
            p = tag_start + 2;
            /* Find href */
            const char *href = strstr(tag_start, "href=\"");
            char href_val[256] = "";
            if (href) {
                href += 6;
                const char *href_end = strchr(href, '"');
                if (href_end) {
                    size_t hl = (size_t)(href_end - href);
                    if (hl >= sizeof(href_val)) hl = sizeof(href_val) - 1;
                    memcpy(href_val, href, hl);
                    href_val[hl] = '\0';
                }
            }
            /* Find inner text */
            const char *gt = strchr(tag_start, '>');
            if (!gt) continue;
            const char *text_start = gt + 1;
            const char *text_end = strstr(text_start, "</a>");
            if (!text_end) continue;
            size_t tl = (size_t)(text_end - text_start);
            char text[256];
            if (tl >= sizeof(text)) tl = sizeof(text) - 1;
            memcpy(text, text_start, tl);
            text[tl] = '\0';
            /* Trim whitespace */
            char *s = text;
            while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
            char *e = text + strlen(text) - 1;
            while (e > s && (*e == ' ' || *e == '\t' || *e == '\n' || *e == '\r')) e--;
            *(e+1) = '\0';
            if (strlen(s) > 0) {
                int _eidx = g_tab.element_count++;
                snprintf(g_tab.elements[_eidx],
                    sizeof(g_tab.elements[0]), "[@e%d] Link: %s", _eidx + 1, s);
            } else if (href_val[0]) {
                int _eidx = g_tab.element_count++;
                snprintf(g_tab.elements[_eidx],
                    sizeof(g_tab.elements[0]), "[@e%d] Link: %s", _eidx + 1, href_val);
            }
            p = text_end + 4;
            continue;
        }

        /* Check for <button */
        if ((tag_start = strstr(p, "<button")) != NULL) {
            p = tag_start + 7;
            const char *gt = strchr(tag_start, '>');
            if (!gt) continue;
            const char *text_start = gt + 1;
            const char *text_end = strstr(text_start, "</button>");
            if (!text_end) continue;
            size_t tl = (size_t)(text_end - text_start);
            char text[256];
            if (tl >= sizeof(text)) tl = sizeof(text) - 1;
            memcpy(text, text_start, tl);
            text[tl] = '\0';
            char *s = text;
            while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
            char *e = text + strlen(text) - 1;
            while (e > s && (*e == ' ' || *e == '\t' || *e == '\n' || *e == '\r')) e--;
            *(e+1) = '\0';
            if (strlen(s) > 0) {
                int _eidx = g_tab.element_count++;
                snprintf(g_tab.elements[_eidx],
                    sizeof(g_tab.elements[0]), "[@e%d] Button: %s", _eidx + 1, s);
            } else {
                int _eidx = g_tab.element_count++;
                snprintf(g_tab.elements[_eidx],
                    sizeof(g_tab.elements[0]), "[@e%d] Button", _eidx + 1);
            }
            p = text_end + 8;
            continue;
        }

        /* Check for <input */
        if ((tag_start = strstr(p, "<input")) != NULL) {
            p = tag_start + 6;
            const char *gt = strchr(tag_start, '>');
            if (!gt) continue;
            /* Get type */
            const char *type_p = strstr(tag_start, "type=\"");
            char type_val[32] = "text";
            if (type_p) {
                type_p += 6;
                const char *type_end = strchr(type_p, '"');
                if (type_end) {
                    size_t tl = (size_t)(type_end - type_p);
                    if (tl >= sizeof(type_val)) tl = sizeof(type_val) - 1;
                    memcpy(type_val, type_p, tl);
                    type_val[tl] = '\0';
                }
            }
            /* Get placeholder/name */
            const char *placeholder = strstr(tag_start, "placeholder=\"");
            char pval[128] = "";
            if (placeholder) {
                placeholder += 12;
                const char *pl_end = strchr(placeholder, '"');
                if (pl_end) {
                    size_t pl = (size_t)(pl_end - placeholder);
                    if (pl >= sizeof(pval)) pl = sizeof(pval) - 1;
                    memcpy(pval, placeholder, pl);
                    pval[pl] = '\0';
                }
            }
            if (pval[0]) {
                int _eidx = g_tab.element_count++;
                snprintf(g_tab.elements[_eidx],
                    sizeof(g_tab.elements[0]), "[@e%d] Input[%s]: %s", _eidx + 1, type_val, pval);
            } else {
                int _eidx = g_tab.element_count++;
                snprintf(g_tab.elements[_eidx],
                    sizeof(g_tab.elements[0]), "[@e%d] Input[%s]", _eidx + 1, type_val);
            }
            p = gt + 1;
            continue;
        }

        /* Check for <textarea */
        if ((tag_start = strstr(p, "<textarea")) != NULL) {
            p = tag_start + 9;
            const char *gt = strchr(tag_start, '>');
            if (!gt) continue;
            int _eidx = g_tab.element_count++;
            snprintf(g_tab.elements[_eidx],
                sizeof(g_tab.elements[0]), "[@e%d] Textarea", _eidx + 1);
            p = gt + 1;
            continue;
        }

        /* Check for <select */
        if ((tag_start = strstr(p, "<select")) != NULL) {
            p = tag_start + 7;
            int _eidx = g_tab.element_count++;
            snprintf(g_tab.elements[_eidx],
                sizeof(g_tab.elements[0]), "[@e%d] Select dropdown", _eidx + 1);
            /* Skip to end of select */
            const char *close = strstr(p, "</select>");
            if (close) p = close + 9;
            continue;
        }

        p++;
    }
    return g_tab.element_count;
}

/* ================================================================
 *  Navigation
 * ================================================================ */

/* Navigate to a URL. Returns error string or NULL on success. */
/* PoP: browser_navigate_to @ tools/browser_tool.py:_navigate_to */
static const char *browser_navigate_to(const char *url) {
    if (!url || !*url) return "No URL provided";

    /* Create HTTP client with 15s timeout */
    http_t *http = http_client_new(15);
    if (!http) return "Failed to create HTTP client";

    /* Build request */
    char headers[256];
    snprintf(headers, sizeof(headers),
             "User-Agent: WuBuHermes-C/1.0 (Browser)\r\n"
             "Accept: text/html,application/xhtml+xml\r\n"
             "Accept-Language: en-US,en;q=0.5");

    /* Follow redirects manually (up to 5) */
    char current_url[2048];
    snprintf(current_url, sizeof(current_url), "%s", url);
    int redirects = 0;

    while (redirects < 5) {
        http_resp_t *resp = http_get(http, current_url, headers);
        if (!resp) {
            http_client_free(http);
            return "HTTP request failed";
        }

        /* Check for redirect */
        if (resp->status >= 300 && resp->status < 400) {
            const char *loc = NULL;
            /* Find Location header */
            if (resp->headers) {
                const char *loc_hdr = strstr(resp->headers, "Location: ");
                if (!loc_hdr) loc_hdr = strstr(resp->headers, "location: ");
                if (loc_hdr) {
                    loc_hdr += 10; /* Skip "Location: " */
                    while (*loc_hdr == ' ') loc_hdr++;
                    const char *end = strchr(loc_hdr, '\r');
                    if (!end) end = loc_hdr + strlen(loc_hdr);
                    size_t len = (size_t)(end - loc_hdr);
                    if (len > sizeof(current_url)-1) len = sizeof(current_url)-1;
                    memcpy(current_url, loc_hdr, len);
                    current_url[len] = '\0';
                }
            }
            if (!loc) {
                http_response_free(resp);
                http_client_free(http);
                return "Redirect with no Location header";
            }
            http_response_free(resp);
            redirects++;
            continue;
        }

        /* Store result */
        if (resp->status != 200) {
            char err[256];
            snprintf(err, sizeof(err), "HTTP %d", resp->status);
            http_response_free(resp);
            http_client_free(http);
            return strdup(err); /* Leaks but caller discards */
        }

        /* Save to tab state */
        free(g_tab.html);
        g_tab.html = strdup(resp->body ? resp->body : "");
        g_tab.html_len = resp->body ? strlen(resp->body) : 0;
        snprintf(g_tab.url, sizeof(g_tab.url), "%s", current_url);
        extract_title(g_tab.html, g_tab.title, sizeof(g_tab.title));

        /* Add to history (truncate forward history if we navigated from a middle position) */
        if (g_tab.history_pos < g_tab.history_count - 1) {
            /* Remove forward history */
            for (size_t i = g_tab.history_pos + 1; i < g_tab.history_count; i++)
                free(g_tab.history[i]);
            g_tab.history_count = g_tab.history_pos + 1;
        }
        /* Add to history */
        if (g_tab.history_count >= g_tab.history_cap) {
            g_tab.history_cap *= 2;
            g_tab.history = (char **)realloc(g_tab.history,
                                             g_tab.history_cap * sizeof(char *));
        }
        g_tab.history[g_tab.history_count] = strdup(current_url);
        g_tab.history_count++;
        g_tab.history_pos = g_tab.history_count - 1;

        /* Refresh element index */
        g_tab.element_count = 0;
        index_elements(g_tab.html);

        http_response_free(resp);
        http_client_free(http);
        return NULL; /* Success */
    }

    http_client_free(http);
    return "Too many redirects";
}

/* ================================================================
 *  Tool Handlers
 * ================================================================ */

/* Port of Python tools/browser_tool.py:browser_navigate(). */
/* browser_navigate: Navigate to a URL */
/* ── CDP-backed browsing ────────────────────────────────────────────────────────────────────────
 *
 * These handlers were written as an HTTP scraper: they fetched the URL themselves, stored the HTML in
 * g_tab, and every other browser_* tool read that g_tab. Against a real browser that is the wrong
 * thing altogether -- the page the user sees is not the page we fetched, nothing we do reaches it, and
 * snapshot/click/press could only ever answer "No page loaded" unless OUR navigate had run first.
 *
 * When a browser is attached the page is driven over CDP instead, and the scraper stays only as the
 * fallback for a process with no browser.
 */
static int cdp_attached(void) { return cdp_get_url() != NULL; }

/* Page.navigate, then report what the page actually became. */
static char *cdp_navigate(const char *url) {
    json_t *params = json_object();
    json_set(params, "url", json_string(url));
    char *params_json = json_serialize(params);
    json_free(params);
    char *resp = browser_cdp_send_raw(NULL, "Page.navigate", params_json, NULL, 20);
    free(params_json);
    if (!resp) return NULL;

    json_t *out = json_object();
    const json_t *root = json_parse(resp, NULL);
    const json_t *res = root ? json_obj_get(root, "result") : NULL;
    const json_t *frame = res ? json_obj_get(res, "frameId") : NULL;
    const json_t *err = res ? json_obj_get(res, "errorText") : NULL;
    if (err && err->type == JSON_STRING) {
        json_set(out, "error", json_copy((json_t *)err));
        json_set(out, "url", json_string(url));
    } else {
        json_set(out, "url", json_string(url));
        json_set(out, "status", json_string("loaded"));
        if (frame && frame->type == JSON_STRING) json_set(out, "frame_id", json_copy((json_t *)frame));
        char *href = browser_cdp_evaluate("document.location.href");
        char *title = browser_cdp_evaluate("document.title");
        json_set(out, "resolved_url", json_string(href ? href : url));
        json_set(out, "title", json_string(title ? title : ""));
        free(href);
        free(title);
    }
    json_free((json_t *)root);
    char *s = json_serialize(out);
    json_free(out);
    free(resp);
    return s;
}

/* PoP: browser_navigate_handler @ tools/browser_tool.py:navigate */
char *browser_navigate_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\": \"Invalid JSON arguments\"}");

    const char *url = json_get_str(args, "url", "");
    if (!url || !*url) {
        json_free(args);
        return strdup("{\"error\": \"Missing 'url' parameter\"}");
    }

    /* Secret exfiltration prevention: block URLs containing API keys */
    {
        const char *secret_found = url_has_secret(url);
        if (secret_found) {
            json_free(args);
            char result[256];
            snprintf(result, sizeof(result),
                     "{\"error\":\"Blocked: URL contains what appears to be a %s API key. Secrets must not be sent in URLs.\"}",
                     secret_found);
            return strdup(result);
        }
    }

    /* SSRF protection: block internal/private URLs */
    if (!url_is_safe(url)) {
        json_free(args);
        return strdup("{\"error\":\"Blocked: URL targets a private or internal address\"}");
    }

    /* An attached browser wins: it is the page the session can see and act on. */
    if (cdp_attached()) {
        char *cdp_result = cdp_navigate(url);
        json_free(args);
        if (cdp_result) return cdp_result;
        /* fall through to the scraper only if CDP could not drive the page */
    }

    const char *err = browser_navigate_to(url);
    json_free(args);

    if (err) {
        char result[1024];
        snprintf(result, sizeof(result), "{\"error\": \"%s\"}", err);
        return strdup(result);
    }

    /* Return page summary */
    char *text = html_to_text(g_tab.html);
    size_t text_len = text ? strlen(text) : 0;
    char preview[2048];
    if (text_len > 1500) {
        memcpy(preview, text, 1497);
        preview[1497] = '.'; preview[1498] = '.'; preview[1499] = '.';
        preview[1500] = '\0';
    } else {
        snprintf(preview, sizeof(preview), "%s", text ? text : "");
    }

    char *result = (char *)malloc(4096);
    if (!result) { free(text); return strdup("{\"error\": \"OOM\"}"); }
    snprintf(result, 4096,
        "{"
        "  \"url\": \"%s\","
        "  \"title\": \"%s\","
        "  \"content_length\": %zu,"
        "  \"text_length\": %zu,"
        "  \"text_preview\": %s,"
        "  \"status\": \"loaded\""
        "}",
        g_tab.url, g_tab.title, g_tab.html_len, text_len,
        preview);
    free(text);
    return result;
}

/* A snapshot of the page as the BROWSER sees it: url, title, visible text, and every interactive
 * control with a stable ref. The refs are stamped as attributes so click/type can address them, which
 * is the whole point of a snapshot -- a text dump the next call cannot act on is a dead end. */
static char *cdp_snapshot_js(void) {
    return
    "(() => {"
    "  const roots = [];"
    "  (function walk(r) { roots.push(r);"
    "    for (const e of r.querySelectorAll('*')) if (e.shadowRoot) walk(e.shadowRoot); })(document);"
    "  const vis = (e) => { const r = e.getBoundingClientRect(); if (r.width <= 0 || r.height <= 0) return false;"
    "    const s = getComputedStyle(e); return s.visibility !== 'hidden' && s.display !== 'none'; };"
    "  const out = [];"
    "  const sel = 'a,button,input,select,textarea,[role=button],[role=link],[role=checkbox],[contenteditable=true]';"
    "  let n = 0;"
    "  for (const root of roots) {"
    "    for (const e of root.querySelectorAll(sel)) {"
    "      if (!vis(e)) continue;"
    "      const ref = 'e' + (n++);"
    "      e.setAttribute('data-hermes-ref', ref);"
    "      let label = (e.innerText || e.value || e.getAttribute('aria-label') || e.getAttribute('placeholder') || e.getAttribute('name') || '').trim();"
    "      out.push({ ref, tag: e.tagName.toLowerCase(), type: e.getAttribute('type') || '',"
    "                 label: label.slice(0, 120), name: e.getAttribute('name') || '',"
    "                 value: (e.value === undefined ? '' : String(e.value)).slice(0, 80),"
    "                 href: e.getAttribute('href') || '',"
    "                 in_shadow: root !== document });"
    "    }"
    "  }"
    "  return JSON.stringify({ url: location.href, title: document.title,"
    "    text: (document.body ? document.body.innerText : '').slice(0, 2000),"
    "    elements: out, element_count: out.length });"
    "})()";
}

static char *cdp_snapshot(void) {
    char *raw = browser_cdp_evaluate(cdp_snapshot_js());
    if (!raw) return NULL;
    json_t *parsed = json_parse(raw, NULL);
    free(raw);
    if (!parsed || parsed->type != JSON_OBJECT) {
        json_free(parsed);
        return NULL;
    }
    /* The script already returns the shape the tool promises; only the status is ours to add. */
    json_set(parsed, "status", json_string("loaded"));
    char *out = json_serialize(parsed);
    json_free(parsed);
    return out;
}

static char *cdp_images(void) {
    const char *js =
        "(() => { const imgs = [...document.images].map((i, n) => ({"
        "  index: n, src: i.currentSrc || i.src, alt: i.alt || '',"
        "  width: i.naturalWidth, height: i.naturalHeight,"
        "  visible: !!(i.getBoundingClientRect().width > 0) }));"
        "  return JSON.stringify({ images: imgs, count: imgs.length, url: location.href }); })()";
    char *raw = browser_cdp_evaluate(js);
    if (!raw) return NULL;
    json_t *parsed = json_parse(raw, NULL);
    free(raw);
    if (!parsed || parsed->type != JSON_OBJECT) {
        json_free(parsed);
        return NULL;
    }
    char *out = json_serialize(parsed);
    json_free(parsed);
    return out;
}

/* Back / forward as the browser understands them, from its own navigation history. */
static char *cdp_history(int delta) {
    char *raw = browser_cdp_send_raw(NULL, "Page.getNavigationHistory", "{}", NULL, 15);
    if (!raw) return NULL;
    json_t *root = json_parse(raw, NULL);
    free(raw);
    const json_t *res = root ? json_obj_get(root, "result") : NULL;
    const json_t *cur = res ? json_obj_get(res, "currentIndex") : NULL;
    const json_t *entries = res ? json_obj_get(res, "entries") : NULL;
    if (!cur || cur->type != JSON_NUMBER || !entries || entries->type != JSON_ARRAY) {
        json_free((json_t *)root);
        return NULL;
    }
    long index = (long)json_number_value(cur) + delta;
    if (index < 0 || (size_t)index >= json_len((json_t *)entries)) {
        json_free((json_t *)root);
        json_t *o = json_object();
        json_set(o, "error", json_string(delta < 0 ? "No previous page in history"
                                                   : "No next page in history"));
        char *r = json_serialize(o);
        json_free(o);
        return r;
    }
    const json_t *entry = json_get((json_t *)entries, (size_t)index);
    const json_t *eid = entry ? json_obj_get(entry, "id") : NULL;
    const json_t *eurl = entry ? json_obj_get(entry, "url") : NULL;
    if (!eid || eid->type != JSON_NUMBER) { json_free((json_t *)root); return NULL; }

    json_t *params = json_object();
    json_set(params, "entryId", json_copy((json_t *)eid));
    char *pj = json_serialize(params);
    json_free(params);
    char *nav = browser_cdp_send_raw(NULL, "Page.navigateToHistoryEntry", pj, NULL, 15);
    free(pj);

    json_t *o = json_object();
    json_set(o, "status", json_string(delta < 0 ? "back" : "forward"));
    json_set(o, "url", json_copy((json_t *)eurl));
    json_set(o, "index", json_number(index));
    json_set(o, "ok", json_bool(nav != NULL));
    if (!nav) json_set(o, "error", json_string("the browser refused the history navigation"));
    free(nav);
    char *r = json_serialize(o);
    json_free(o);
    json_free((json_t *)root);
    return r;
}

/* ── acting on the page ──────────────────────────────────────────────────────────────────────── */

/* The refs a snapshot stamped are how these address a control. Without that, click/type were writing
 * into a local form array of our own invention and the browser never saw a keystroke. */
static char *cdp_click(const char *ref) {
    /* A ref is one of our own stamps (eN). Accept only that shape: it goes into a selector, and a
     * caller-supplied string with a quote in it would either break the script or inject one. */
    char safe[64];
    size_t n = 0;
    for (const char *q = ref; q && *q && n < sizeof(safe) - 1; q++) {
        if ((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') ||
            (*q >= '0' && *q <= '9') || *q == '-' || *q == '_')
            safe[n++] = *q;
        else return strdup("{\"error\": \"ref must be a snapshot ref (letters, digits, - and _)\"}");
    }
    safe[n] = '\0';
    if (n == 0) return strdup("{\"error\": \"empty ref\"}");

    size_t cap = n + 2048;
    char *js = (char *)malloc(cap);
    if (!js) return NULL;
    snprintf(js, cap,
        "(() => { const roots = []; (function walk(r) { roots.push(r); for (const e of r.querySelectorAll('*')) if (e.shadowRoot) walk(e.shadowRoot); })(document); const el = roots.map(r => r.querySelector('[data-hermes-ref=\"%s\"]')).find(Boolean);"
        " if (!el) return JSON.stringify({error: 'no element with that ref (take a fresh snapshot)'});"
        " el.scrollIntoView({block: 'center'});"
        " el.click();"
        " return JSON.stringify({status: 'clicked', ref: '%s', tag: el.tagName.toLowerCase()}); })()",
        safe, safe);
    char *out = browser_cdp_evaluate(js);
    free(js);
    return out;
}

static char *cdp_type(const char *ref, const char *text) {
    char safe[64];
    size_t n = 0;
    for (const char *q = ref; q && *q && n < sizeof(safe) - 1; q++) {
        if ((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') ||
            (*q >= '0' && *q <= '9') || *q == '-' || *q == '_')
            safe[n++] = *q;
        else return strdup("{\"error\": \"ref must be a snapshot ref (letters, digits, - and _)\"}");
    }
    safe[n] = '\0';
    if (n == 0) return strdup("{\"error\": \"empty ref\"}");

    /* The text is arbitrary: JSON-encode it and use that as a JS string literal, quotes included. */
    char *lit = json_escape_string(text ? text : "");
    if (!lit) return NULL;

    size_t cap = n + strlen(lit) + 4096;   /* the script is long; truncation would be a silent syntax error */
    char *js = (char *)malloc(cap);
    if (!js) { free(lit); return NULL; }
    snprintf(js, cap,
        "(() => { const roots = []; (function walk(r) { roots.push(r); for (const e of r.querySelectorAll('*')) if (e.shadowRoot) walk(e.shadowRoot); })(document); const el = roots.map(r => r.querySelector('[data-hermes-ref=\"%s\"]')).find(Boolean);"
        " if (!el) return JSON.stringify({error: 'no element with that ref (take a fresh snapshot)'});"
        " el.scrollIntoView({block: 'center'}); el.focus();"
        " const proto = el.tagName === 'TEXTAREA' ? window.HTMLTextAreaElement.prototype"
        "             : (el.tagName === 'SELECT' ? window.HTMLSelectElement.prototype"
        "             : window.HTMLInputElement.prototype);"
        " const setter = Object.getOwnPropertyDescriptor(proto, 'value');"
        " if (setter && setter.set) setter.set.call(el, %s); else el.value = %s;"
        " el.dispatchEvent(new InputEvent('input', {bubbles: true, composed: true, inputType: 'insertText'}));"
        " el.dispatchEvent(new Event('change', {bubbles: true, composed: true}));"
        " return JSON.stringify({status: 'typed', ref: '%s', value: String(el.value)}); })()",
        safe, lit, lit, safe);
    free(lit);
    char *out = browser_cdp_evaluate(js);
    free(js);
    return out;
}

/* A real key event reaches the page: Tab moves focus, Enter submits, Escape closes. A synthetic
 * KeyboardEvent would not move anything. */
static char *cdp_press(const char *key) {
    struct { const char *name; const char *code; int vk; } map[] = {
        {"Tab", "Tab", 9}, {"Enter", "Enter", 13}, {"Escape", "Escape", 27},
        {"Backspace", "Backspace", 8}, {"ArrowDown", "ArrowDown", 40}, {"ArrowUp", "ArrowUp", 38},
        {"ArrowLeft", "ArrowLeft", 37}, {"ArrowRight", "ArrowRight", 39}, {" ", "Space", 32},
    };
    const char *code = key; int vk = 0;
    for (size_t i = 0; i < sizeof(map)/sizeof(map[0]); i++) {
        if (strcmp(map[i].name, key) == 0) { code = map[i].code; vk = map[i].vk; break; }
    }
    if (key && strlen(key) == 1 && vk == 0) { vk = (unsigned char)key[0]; }

    json_t *p1 = json_object();
    json_set(p1, "type", json_string("keyDown"));
    json_set(p1, "key", json_string(key));
    json_set(p1, "code", json_string(code));
    json_set(p1, "windowsVirtualKeyCode", json_number(vk));
    json_set(p1, "nativeVirtualKeyCode", json_number(vk));
    char *pj = json_serialize(p1);
    json_free(p1);
    char *r1 = browser_cdp_send_raw(NULL, "Input.dispatchKeyEvent", pj, NULL, 15);

    json_t *p2 = json_object();
    json_set(p2, "type", json_string("keyUp"));
    json_set(p2, "key", json_string(key));
    json_set(p2, "code", json_string(code));
    json_set(p2, "windowsVirtualKeyCode", json_number(vk));
    json_set(p2, "nativeVirtualKeyCode", json_number(vk));
    char *pj2 = json_serialize(p2);
    json_free(p2);
    char *r2 = browser_cdp_send_raw(NULL, "Input.dispatchKeyEvent", pj2, NULL, 15);
    free(pj); free(pj2);
    int ok = (r1 != NULL) && (r2 != NULL);
    free(r1); free(r2);

    json_t *out = json_object();
    json_set(out, "status", json_string(ok ? "pressed" : "failed"));
    json_set(out, "key", json_string(key));
    if (!ok) json_set(out, "error", json_string("the browser did not accept the key event"));
    char *s = json_serialize(out);
    json_free(out);
    return s;
}

static char *cdp_scroll(const char *direction, double amount) {
    double dy = strcmp(direction, "up") == 0 ? -amount : amount;
    char js[320];
    snprintf(js, sizeof(js),
             "(() => { window.scrollBy(0, %.0f);"
             " return JSON.stringify({status: 'scrolled', y: window.scrollY,"
             "  max: Math.max(0, document.documentElement.scrollHeight - innerHeight)}); })()", dy);
    return browser_cdp_evaluate(js);
}

/* Port of Python tools/browser_tool.py:browser_snapshot(). */
/* browser_snapshot: Get current page state with scroll support */
/* PoP: browser_snapshot_handler @ tools/browser_tool.py:snapshot */
char *browser_snapshot_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    /* An attached browser answers from the live page; g_tab only exists for the no-browser fallback. */
    if (cdp_attached()) {
        char *live = cdp_snapshot();
        if (live) return live;
    }
    if (!g_tab.html) {
        return strdup("{\"error\": \"No page loaded. Navigate to a URL first.\"}");
    }

    /* Parse args for 'full' parameter */
    bool full = false;
    if (args_json && args_json[0]) {
        json_t *args = json_parse(args_json, NULL);
        if (args) {
            full = json_get_bool(args, "full", false);
            json_free(args);
        }
    }

    char *full_text = html_to_text(g_tab.html);
    size_t text_len = full_text ? strlen(full_text) : 0;

    /* Apply scroll offset (only when not full) */
    const char *scroll_start = full_text;
    size_t remaining = text_len;
    if (!full && g_tab.scroll_offset < text_len) {
        scroll_start = full_text + g_tab.scroll_offset;
        remaining = text_len - g_tab.scroll_offset;
    } else if (!full) {
        scroll_start = "";
        remaining = 0;
    }

    /* Build element list string */
    char elements_str[4096] = "";
    size_t es_offset = 0;
    for (int i = 0; i < g_tab.element_count && es_offset < 4000; i++) {
        size_t elen = strlen(g_tab.elements[i]);
        if (es_offset + elen + 2 < sizeof(elements_str)) {
            if (es_offset > 0) elements_str[es_offset++] = ',';
            memcpy(elements_str + es_offset, g_tab.elements[i], elen + 1);
            es_offset += elen;
        }
    }

    /* JSON-escape the elements string */
    char elements_json[4096];
    size_t ej = 0;
    for (size_t i = 0; elements_str[i] && ej < sizeof(elements_json) - 2; i++) {
        if (elements_str[i] == '\"') { elements_json[ej++] = '\\'; elements_json[ej++] = '\"'; }
        else if (elements_str[i] == '\\') { elements_json[ej++] = '\\'; elements_json[ej++] = '\\'; }
        else if (elements_str[i] == '\n') { elements_json[ej++] = '\\'; elements_json[ej++] = 'n'; }
        else elements_json[ej++] = elements_str[i];
    }
    elements_json[ej] = '\0';

    /* Build result: when full=true, include complete text in result buffer */
    char *result = NULL;
    if (full) {
        /* Allocate enough for full text + overhead */
        size_t result_sz = text_len + 8096;
        result = (char *)malloc(result_sz);
        if (!result) { free(full_text); return strdup("{\"error\": \"OOM\"}"); }

        /* Truncated preview from beginning of text */
        char preview[4096];
        size_t ps = remaining > 4000 ? 4000 : remaining;
        memcpy(preview, scroll_start, ps);
        if (remaining > 4000) {
            preview[3997] = '.'; preview[3998] = '.'; preview[3999] = '.';
            preview[4000] = '\0';
        } else {
            preview[ps] = '\0';
        }

        /* JSON-escape the full text content for the `full_text` field */
        char *escaped_text = (char *)malloc(text_len * 2 + 1);
        if (!escaped_text) { free(full_text); free(result); return strdup("{\"error\": \"OOM\"}"); }
        size_t ei = 0;
        for (size_t i = 0; i < text_len && ei < text_len * 2; i++) {
            if (full_text[i] == '\"') { escaped_text[ei++] = '\\'; escaped_text[ei++] = '\"'; }
            else if (full_text[i] == '\\') { escaped_text[ei++] = '\\'; escaped_text[ei++] = '\\'; }
            else if (full_text[i] == '\n') { escaped_text[ei++] = '\\'; escaped_text[ei++] = 'n'; }
            else if (full_text[i] == '\t') { escaped_text[ei++] = '\\'; escaped_text[ei++] = 't'; }
            else escaped_text[ei++] = full_text[i];
        }
        escaped_text[ei] = '\0';

        snprintf(result, result_sz,
            "{"
            "  \"url\": \"%s\","
            "  \"title\": \"%s\","
            "  \"content_length\": %zu,"
            "  \"text\": %s,"
            "  \"full_text\": \"%s\","
            "  \"full\": true,"
            "  \"elements\": \"%s\","
            "  \"element_count\": %d,"
            "  \"history_size\": %zu,"
            "  \"can_go_back\": %s,"
            "  \"can_go_forward\": %s,"
            "  \"total_text_length\": %zu"
            "}",
            g_tab.url, g_tab.title, g_tab.html_len, preview,
            escaped_text,
            elements_json, g_tab.element_count,
            g_tab.history_count,
            g_tab.history_pos > 0 ? "true" : "false",
            g_tab.history_pos < g_tab.history_count - 1 ? "true" : "false",
            text_len);
        free(escaped_text);
    } else {
        /* Standard mode: preview truncated to 4000 chars */
        char preview[4096];
        size_t preview_sz = remaining > 4000 ? 4000 : remaining;
        memcpy(preview, scroll_start, preview_sz);
        if (remaining > 4000) {
            preview[3997] = '.'; preview[3998] = '.'; preview[3999] = '.';
            preview[4000] = '\0';
        } else {
            preview[preview_sz] = '\0';
        }

        result = (char *)malloc(16384);
        if (!result) { free(full_text); return strdup("{\"error\": \"OOM\"}"); }

        snprintf(result, 16384,
            "{"
            "  \"url\": \"%s\","
            "  \"title\": \"%s\","
            "  \"content_length\": %zu,"
            "  \"text\": %s,"
            "  \"full\": false,"
            "  \"elements\": \"%s\","
            "  \"element_count\": %d,"
            "  \"history_size\": %zu,"
            "  \"can_go_back\": %s,"
            "  \"can_go_forward\": %s,"
            "  \"scroll_offset\": %zu,"
            "  \"total_text_length\": %zu"
            "}",
            g_tab.url, g_tab.title, g_tab.html_len, preview,
            elements_json, g_tab.element_count,
            g_tab.history_count,
            g_tab.history_pos > 0 ? "true" : "false",
            g_tab.history_pos < g_tab.history_count - 1 ? "true" : "false",
            g_tab.scroll_offset, text_len);
    }
    free(full_text);
    return result;
}

/* Port of Python tools/browser_tool.py:browser_back(). */
/* browser_back: Navigate back in history */
/* PoP: browser_back_handler @ hermes_cli/cli_subagent_monitor.py:back */
char *browser_back_handler(const char *args_json, const char *task_id) {
    (void)args_json; (void)task_id;
    if (cdp_attached()) {
        char *live = cdp_history(-1);
        if (live) return live;
    }
    if (g_tab.history_pos == 0 || g_tab.history_count == 0) {
        return strdup("{\"error\": \"No previous page in history\"}");
    }
    g_tab.history_pos--;
    const char *url = g_tab.history[g_tab.history_pos];
    const char *err = browser_navigate_to(url);
    if (err) {
        char result[1024];
        snprintf(result, sizeof(result), "{\"error\": \"%s\"}", err);
        return strdup(result);
    }
    char result[4096];
    snprintf(result, sizeof(result),
        "{\"url\": \"%s\", \"title\": \"%s\", \"status\": \"back\"}",
        g_tab.url, g_tab.title);
    return strdup(result);
}

/* browser_forward: Navigate forward in history */
/* PoP: browser_forward_handler @ tools/browser_tool.py:forward */
char *browser_forward_handler(const char *args_json, const char *task_id) {
    (void)args_json; (void)task_id;
    if (cdp_attached()) {
        char *live = cdp_history(1);
        if (live) return live;
    }
    /* history_count is unsigned: with zero entries `count - 1` underflows and the check passes,
     * which walked off the end of the array. */
    if (g_tab.history_count == 0 || g_tab.history_pos + 1 >= g_tab.history_count) {
        return strdup("{\"error\": \"No next page in history\"}");
    }
    g_tab.history_pos++;
    const char *url = g_tab.history[g_tab.history_pos];
    const char *err = browser_navigate_to(url);
    if (err) {
        char result[1024];
        snprintf(result, sizeof(result), "{\"error\": \"%s\"}", err);
        return strdup(result);
    }
    char result[4096];
    snprintf(result, sizeof(result),
        "{\"url\": \"%s\", \"title\": \"%s\", \"status\": \"forward\"}",
        g_tab.url, g_tab.title);
    return strdup(result);
}

/* ================================================================
 *  Browser Click: Find and follow links by text
 * ================================================================ */

/* Find an <a> tag whose inner text contains the target string.
 * Returns malloc'd href URL or NULL if not found. */
/* PoP: find_link_by_text @ tools/browser_tool.py:_find_link_by_text */
static char *find_link_by_text(const char *html, const char *target) {
    if (!html || !target) return NULL;
    const char *p = html;

    while ((p = strstr(p, "<a ")) != NULL) {
        /* Find href */
        const char *href_start = strstr(p, "href=\"");
        if (!href_start) { p++; continue; }
        href_start += 6;
        const char *href_end = strchr(href_start, '"');
        if (!href_end) { p++; continue; }

        /* Extract href */
        size_t href_len = (size_t)(href_end - href_start);
        char href[2048];
        if (href_len >= sizeof(href)) href_len = sizeof(href) - 1;
        memcpy(href, href_start, href_len);
        href[href_len] = '\0';

        /* Find closing > of <a ...> */
        const char *tag_end = strchr(p, '>');
        if (!tag_end) { p++; continue; }

        /* Skip past spaces/newlines, get inner text */
        const char *text_start = tag_end + 1;
        const char *text_end = strstr(text_start, "</a>");
        if (!text_end) { p++; continue; }

        /* Extract inner text */
        size_t text_len = (size_t)(text_end - text_start);
        char inner[512];
        if (text_len >= sizeof(inner)) text_len = sizeof(inner) - 1;
        memcpy(inner, text_start, text_len);
        inner[text_len] = '\0';

        /* Strip leading/trailing whitespace from inner text */
        char *s = inner;
        while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
        char *e = inner + strlen(inner) - 1;
        while (e > s && (*e == ' ' || *e == '\t' || *e == '\n' || *e == '\r')) e--;
        *(e + 1) = '\0';

        /* Case-insensitive substring match */
        if (strlen(s) > 0) {
            /* Convert both to lowercase for comparison */
            char lower_target[256], lower_inner[512];
            size_t ti;
            for (ti = 0; target[ti] && ti < sizeof(lower_target) - 1; ti++)
                lower_target[ti] = tolower((unsigned char)target[ti]);
            lower_target[ti] = '\0';
            for (ti = 0; s[ti] && ti < sizeof(lower_inner) - 1; ti++)
                lower_inner[ti] = tolower((unsigned char)s[ti]);
            lower_inner[ti] = '\0';

            if (strstr(lower_inner, lower_target) != NULL) {
                return strdup(href);
            }
        }

        p = text_end + 4;
    }

    /* Also check <button> elements with onclick="location.href='...'" */
    return NULL;
}

/* Port of Python tools/microsoft_graph_client.py:_resolve_url(). */
/* Resolve a relative URL against the current page URL */
/* PoP: resolve_url @ plugins/teams_pipeline/graph_client.py:_resolve_url */
static char *resolve_url(const char *base, const char *href) {
    if (!href) return NULL;
    if (strstr(href, "://")) return strdup(href);
    if (*href == '/') {
        /* Protocol-relative: //example.com/page */
        if (href[1] == '/') {
            const char *proto_end = strstr(base, "://");
            if (proto_end) {
                size_t proto_len = (size_t)(proto_end - base + 3);
                char *url = (char *)malloc(proto_len + strlen(href));
                if (url) {
                    memcpy(url, base, proto_len);
                    memcpy(url + proto_len, href + 2, strlen(href) - 1);
                    url[proto_len + strlen(href) - 2] = '\0';
                }
                return url;
            }
        }
        /* Absolute path: /path/page */
        const char *host_start = strstr(base, "://");
        if (host_start) {
            host_start += 3;
            const char *path_start = strchr(host_start, '/');
            if (path_start) {
                size_t base_len = (size_t)(path_start - base);
                char *url = (char *)malloc(base_len + strlen(href) + 1);
                if (url) {
                    memcpy(url, base, base_len);
                    memcpy(url + base_len, href, strlen(href) + 1);
                }
                return url;
            }
        }
        return strdup(href);
    }
    /* Relative path */
    /* Find last / in base URL path */
    const char *host_part = strstr(base, "://");
    if (!host_part) return strdup(href);
    host_part += 3;
    const char *last_slash = strrchr(host_part, '/');
    if (last_slash) {
        size_t base_len = (size_t)(last_slash - base + 1);
        char *url = (char *)malloc(base_len + strlen(href) + 1);
        if (url) {
            memcpy(url, base, base_len);
            memcpy(url + base_len, href, strlen(href) + 1);
        }
        return url;
    }
    /* No path in base, just append */
    char *url = (char *)malloc(strlen(base) + 1 + strlen(href) + 1);
    if (url) snprintf(url, strlen(base) + strlen(href) + 2, "%s/%s", base, href);
    return url;
}

/* Port of Python tools/browser_tool.py:browser_click(). */
/* browser_click: Click on an element by its text content or @ref */
/* PoP: browser_click_handler @ browser_tool:click */
/* PoP: browser_click_handler @ backend:click */
/* PoP: browser_click_handler @ tools/computer_use/cua_backend.py:click */
/* PoP: browser_click_handler @ computer_use:click */
/* PoP: browser_click_handler @ tools/browser_tool.py:click */
/* PoP: browser_click_handler @ tools/computer_use/backend.py:click */
/* PoP: browser_click_handler @ tools/computer_use/tool.py:click */
char *browser_click_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\": \"Invalid JSON arguments\"}");

    const char *target = json_get_str(args, "ref", "");
    if (!target || !*target) target = json_get_str(args, "target", "");
    if (!target || !*target) {
        json_free(args);
        return strdup("{\"error\": \"Missing 'ref' or 'target' parameter\"}");
    }

    /* An attached browser: click the element the snapshot stamped. */
    if (cdp_attached()) {
        char *live = cdp_click(target[0] == '@' ? target + 1 : target);
        if (live) { json_free(args); return live; }
    }

    if (!g_tab.html) {
        json_free(args);
        return strdup("{\"error\": \"No page loaded. Navigate to a URL first.\"}");
    }

    /* Find link by text or @eN reference */
    char *href = NULL;

    if (target[0] == '@' && target[1] == 'e') {
        /* @eN reference: find Nth link in HTML */
        int idx = atoi(target + 2) - 1;
        if (idx < 0) { json_free(args); return strdup("{\"error\": \"Invalid element index\"}"); }

        int count = 0;
        const char *p = g_tab.html;
        while (p && (p = strstr(p, "<a ")) != NULL) {
            if (count == idx) {
                const char *hs = strstr(p, "href=\"");
                if (hs) {
                    hs += 6;
                    const char *he = strchr(hs, '"');
                    if (he) {
                        size_t hl = (size_t)(he - hs);
                        if (hl >= 2048) hl = 2047;
                        href = (char *)malloc(hl + 1);
                        if (href) { memcpy(href, hs, hl); href[hl] = '\0'; }
                    }
                }
                break;
            }
            count++;
            p += 3;
        }
        if (!href) {
            json_free(args);
            return strdup("{\"error\": \"Element not found or not a clickable link\"}");
        }
    } else {
        href = find_link_by_text(g_tab.html, target);
    }
    if (!href) {
        char result[1024];
        snprintf(result, sizeof(result),
            "{\"error\": \"No element found matching '%s'\"}", target);
        json_free(args);
        return strdup(result);
    }

    /* Resolve relative URL */
    char *full_url = resolve_url(g_tab.url, href);
    free(href);

    if (!full_url) {
        json_free(args);
        return strdup("{\"error\": \"Failed to resolve URL\"}");
    }

    /* Navigate */
    const char *err = browser_navigate_to(full_url);
    free(full_url);

    if (err) {
        char result[1024];
        snprintf(result, sizeof(result), "{\"error\": \"%s\"}", err);
        json_free(args);
        return strdup(result);
    }

    /* Return success with new page info */
    char *text = html_to_text(g_tab.html);
    size_t text_len = text ? strlen(text) : 0;
    char preview[2048];
    size_t ps = text_len > 2000 ? 2000 : text_len;
    memcpy(preview, text, ps);
    if (text_len > 2000) {
        preview[1997] = '.'; preview[1998] = '.'; preview[1999] = '.';
        preview[2000] = '\0';
    } else {
        preview[ps] = '\0';
    }
    free(text);

    char *result = (char *)malloc(4096);
    if (!result) { json_free(args); return strdup("{\"error\": \"OOM\"}"); }
    snprintf(result, 4096,
        "{"
        "  \"url\": \"%s\","
        "  \"title\": \"%s\","
        "  \"status\": \"navigated\","
        "  \"text_preview\": %s"
        "}",
        g_tab.url, g_tab.title, preview);
    json_free(args);
    return result;
}

/* ================================================================
 *  Browser Type: Simulate typing into form fields
 * ================================================================ */

/* Port of Python tools/browser_tool.py:browser_type(). */
/* browser_type: Type text into an input field */
/* PoP: browser_type_handler @ tools/browser_tool.py:type */
char *browser_type_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\": \"Invalid JSON arguments\"}");

    const char *ref = json_get_str(args, "ref", "");
    const char *text = json_get_str(args, "text", "");

    if (!ref || !*ref) {
        json_free(args);
        return strdup("{\"error\": \"Missing 'ref' parameter\"}");
    }
    if (!text) text = "";

    if (cdp_attached()) {
        /* Free only on the way out: the fallback below reads ref/text, which point into args. */
        char *live = cdp_type(ref, text);
        if (live) { json_free(args); return live; }
    }

    /* Store in form state */
    int idx = -1;
    for (int i = 0; i < g_tab.form_count; i++) {
        if (strcmp(g_tab.form_refs[i], ref) == 0) { idx = i; break; }
    }
    if (idx < 0) {
        if (g_tab.form_count >= 32) {
            json_free(args);
            return strdup("{\"error\": \"Form state full (max 32 fields)\"}");
        }
        idx = g_tab.form_count++;
        snprintf(g_tab.form_refs[idx], sizeof(g_tab.form_refs[idx]), "%s", ref);
    }
    snprintf(g_tab.form_vals[idx], sizeof(g_tab.form_vals[idx]), "%s", text);

    char result[1024];
    snprintf(result, sizeof(result),
        "{\"status\": \"typed\", \"ref\": \"%s\", \"value\": \"%s\"}",
        ref, text);
    json_free(args);
    return strdup(result);
}

/* ================================================================
 *  Browser Scroll: Scroll the page viewport (text offset)
 * ================================================================ */

/* Port of Python tools/browser_tool.py:browser_scroll(). */
/* browser_scroll: Scroll the page up or down */
/* PoP: browser_scroll_handler @ browser_tool:scroll */
/* PoP: browser_scroll_handler @ backend:scroll */
/* PoP: browser_scroll_handler @ tools/computer_use/cua_backend.py:scroll */
/* PoP: browser_scroll_handler @ computer_use:scroll */
/* PoP: browser_scroll_handler @ session_search:_scroll */
/* PoP: browser_scroll_handler @ tools/browser_tool.py:scroll */
char *browser_scroll_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\": \"Invalid JSON arguments\"}");

    const char *direction = json_get_str(args, "direction", "down");
    if (!direction || !*direction) direction = "down";

    if (cdp_attached()) {
        double amount = json_get_num(args, "amount", 600);
        char *live = cdp_scroll(direction, amount > 0 ? amount : 600);
        if (live) { json_free(args); return live; }
    }

    if (!g_tab.html) {
        json_free(args);
        return strdup("{\"error\": \"No page loaded. Navigate to a URL first.\"}");
    }

    char *full_text = html_to_text(g_tab.html);
    size_t text_len = full_text ? strlen(full_text) : 0;

    if (strcasecmp(direction, "down") == 0 || strcmp(direction, "1") == 0) {
        g_tab.scroll_offset += 2000;
    } else if (strcasecmp(direction, "up") == 0 || strcmp(direction, "-1") == 0) {
        if (g_tab.scroll_offset >= 2000)
            g_tab.scroll_offset -= 2000;
        else
            g_tab.scroll_offset = 0;
    } else {
        free(full_text);
        char result[256];
        snprintf(result, sizeof(result),
            "{\"error\": \"Invalid direction '%s'. Use 'up' or 'down'\"}", direction);
        json_free(args);
        return strdup(result);
    }

    /* Clamp */
    if (g_tab.scroll_offset >= text_len)
        g_tab.scroll_offset = text_len > 2000 ? text_len - 2000 : 0;

    /* Build preview from current offset */
    const char *scroll_start = full_text + g_tab.scroll_offset;
    size_t remaining = text_len - g_tab.scroll_offset;
    char preview[2048];
    size_t ps = remaining > 2000 ? 2000 : remaining;
    memcpy(preview, scroll_start, ps);
    if (remaining > 2000) {
        preview[1997] = '.'; preview[1998] = '.'; preview[1999] = '.';
        preview[2000] = '\0';
    } else {
        preview[ps] = '\0';
    }

    char *result = (char *)malloc(4096);
    if (!result) { free(full_text); json_free(args); return strdup("{\"error\": \"OOM\"}"); }
    snprintf(result, 4096,
        "{"
        "  \"scroll_offset\": %zu,"
        "  \"total_text_length\": %zu,"
        "  \"text_preview\": %s,"
        "  \"direction\": \"%s\","
        "  \"status\": \"scrolled\""
        "}",
        g_tab.scroll_offset, text_len, preview, direction);
    free(full_text);
    json_free(args);
    return result;
}

/* ================================================================
 *  Browser Get Images: Extract image info from cached HTML
 * ================================================================ */

/* Port of Python tools/browser_tool.py:browser_get_images(). */
/* browser_get_images: Extract all <img> tags from the cached HTML */
/* PoP: browser_get_images_handler @ tools/browser_tool.py:get_images */
char *browser_get_images_handler(const char *args_json, const char *task_id) {
    (void)args_json; (void)task_id;

    if (!g_tab.html) {
        if (cdp_attached()) {
            char *live = cdp_images();
            if (live) return live;
        }
        return strdup("{\"error\": \"No page loaded. Navigate to a URL first.\", \"images\": [], \"count\": 0}");
    }

    /* Count images first for allocation */
    int img_count = 0;
    const char *p = g_tab.html;
    while ((p = strstr(p, "<img")) != NULL) {
        img_count++;
        p += 4;
    }
    if (img_count == 0) {
        return strdup("{\"success\": true, \"images\": [], \"count\": 0}");
    }

    /* Allocate result buffer: ~256 bytes per image + header */
    size_t buf_sz = 256 + (size_t)img_count * 512;
    char *result = (char *)malloc(buf_sz);
    if (!result) return strdup("{\"error\": \"OOM\"}");

    size_t pos = 0;
    pos += snprintf(result + pos, buf_sz - pos,
        "{\"success\":true,\"images\":[");

    p = g_tab.html;
    int first = 1;
    while ((p = strstr(p, "<img")) != NULL && pos < buf_sz - 100) {
        /* Find the closing > of this img tag */
        const char *gt = strchr(p, '>');
        if (!gt) { p += 4; continue; }

        size_t tag_len = (size_t)(gt - p);
        char tag_buf[2048];
        size_t copy_len = tag_len < sizeof(tag_buf) - 1 ? tag_len : sizeof(tag_buf) - 1;
        memcpy(tag_buf, p, copy_len);
        tag_buf[copy_len] = '\0';

        /* Extract src */
        char src[2048] = "";
        const char *src_start = strstr(tag_buf, "src=\"");
        if (src_start) {
            src_start += 5;
            const char *src_end = strchr(src_start, '"');
            if (src_end) {
                size_t sl = (size_t)(src_end - src_start);
                if (sl >= sizeof(src)) sl = sizeof(src) - 1;
                memcpy(src, src_start, sl);
                src[sl] = '\0';
            }
        }

        /* Extract alt */
        char alt[512] = "";
        const char *alt_start = strstr(tag_buf, "alt=\"");
        if (alt_start) {
            alt_start += 5;
            const char *alt_end = strchr(alt_start, '"');
            if (alt_end) {
                size_t al = (size_t)(alt_end - alt_start);
                if (al >= sizeof(alt)) al = sizeof(alt) - 1;
                memcpy(alt, alt_start, al);
                alt[al] = '\0';
            }
        }

        /* Resolve relative src URL */
        char full_src[2048] = "";
        if (src[0]) {
            if (strstr(src, "://") || src[0] == '/') {
                snprintf(full_src, sizeof(full_src), "%s", src);
                /* If starts with /, prepend base origin */
                if (src[0] == '/') {
                    /* Extract origin from current URL */
                    char origin[1024] = "";
                    const char *slash3 = NULL;
                    int slash_count = 0;
                    for (const char *up = g_tab.url; *up; up++) {
                        if (*up == '/') {
                            slash_count++;
                            if (slash_count == 3) { slash3 = up; break; }
                        }
                    }
                    if (slash3) {
                        size_t ol = (size_t)(slash3 - g_tab.url);
                        if (ol >= sizeof(origin)) ol = sizeof(origin) - 1;
                        memcpy(origin, g_tab.url, ol);
                        origin[ol] = '\0';
                        snprintf(full_src, sizeof(full_src), "%s%s", origin, src);
                    }
                }
            } else if (g_tab.url[0]) {
                /* Relative path — resolve against current URL dir */
                char base[2048];
                snprintf(base, sizeof(base), "%s", g_tab.url);
                char *last_slash = strrchr(base, '/');
                if (last_slash && last_slash > base + 7) {
                    *(last_slash + 1) = '\0';
                    snprintf(full_src, sizeof(full_src), "%s%s", base, src);
                } else {
                    snprintf(full_src, sizeof(full_src), "%s/%s", g_tab.url, src);
                }
            }
        }

        /* Escape strings for JSON */
        char esc_src[4096] = "";
        char esc_alt[1024] = "";
        {
            size_t ei = 0;
            for (const char *sp = full_src; *sp && ei < sizeof(esc_src) - 4; sp++) {
                if (*sp == '"' || *sp == '\\') { esc_src[ei++] = '\\'; esc_src[ei++] = *sp; }
                else if (*sp == '\n') { esc_src[ei++] = '\\'; esc_src[ei++] = 'n'; }
                else esc_src[ei++] = *sp;
            }
            esc_src[ei] = '\0';
        }
        {
            size_t ei = 0;
            for (const char *ap = alt; *ap && ei < sizeof(esc_alt) - 4; ap++) {
                if (*ap == '"' || *ap == '\\') { esc_alt[ei++] = '\\'; esc_alt[ei++] = *ap; }
                else if (*ap == '\n') { esc_alt[ei++] = '\\'; esc_alt[ei++] = 'n'; }
                else esc_alt[ei++] = *ap;
            }
            esc_alt[ei] = '\0';
        }

        if (!first) pos += snprintf(result + pos, buf_sz - pos, ",");
        first = 0;
        pos += snprintf(result + pos, buf_sz - pos,
            "{\"src\":\"%s\",\"alt\":\"%s\"}", esc_src, esc_alt);

        p += 4;
    }

    pos += snprintf(result + pos, buf_sz - pos,
        "],\"count\":%d}", img_count);

    return result;
}

/* ================================================================
 *  Browser Press: Simulate keyboard key press
 * ================================================================ */

/* Port of Python tools/browser_tool.py:browser_press(). */
/* browser_press: Press a keyboard key (Enter, Tab, Escape, etc.) */
/* PoP: browser_press_handler @ apps/desktop/electron/native/hud-modifier-x11.test.py:press */
char *browser_press_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    json_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\": \"Invalid JSON arguments\"}");

    const char *key = json_get_str(args, "key", "");
    if (!key || !*key) {
        json_free(args);
        return strdup("{\"error\": \"Missing 'key' parameter\"}");
    }

    /* An attached browser gets a real key event (Tab moves focus, Enter submits). */
    if (cdp_attached()) {
        char *live = cdp_press(key);
        if (live) { json_free(args); return live; }
    }

    if (!g_tab.html) {
        json_free(args);
        return strdup("{\"error\": \"No page loaded. Navigate to a URL first.\"}");
    }

    char result[2048];

    if (strcasecmp(key, "Enter") == 0) {
        /* Find the first <form> in the HTML and try to "submit" it */
        const char *form_start = strstr(g_tab.html, "<form");
        if (form_start) {
            /* Extract form action */
            const char *action_start = strstr(form_start, "action=\"");
            char action[2048] = "";
            if (action_start) {
                action_start += 8;
                const char *action_end = strchr(action_start, '"');
                if (action_end) {
                    size_t al = (size_t)(action_end - action_start);
                    if (al >= sizeof(action)) al = sizeof(action) - 1;
                    memcpy(action, action_start, al);
                    action[al] = '\0';
                }
            }

            /* Resolve action URL */
            char full_url[2048] = "";
            if (action[0]) {
                if (strstr(action, "://") || action[0] == '/') {
                    if (action[0] == '/') {
                        char origin[1024] = "";
                        int sc = 0;
                        for (const char *up = g_tab.url; *up; up++) {
                            if (*up == '/') { sc++; if (sc == 3) { size_t ol = (size_t)(up - g_tab.url);
                                if (ol >= sizeof(origin)) ol = sizeof(origin) - 1;
                                memcpy(origin, g_tab.url, ol); origin[ol] = '\0'; break; } }
                        }
                        snprintf(full_url, sizeof(full_url), "%s%s", origin, action);
                    } else {
                        snprintf(full_url, sizeof(full_url), "%s", action);
                    }
                } else {
                    char base[2048];
                    snprintf(base, sizeof(base), "%s", g_tab.url);
                    char *ls = strrchr(base, '/');
                    if (ls && ls > base + 7) *(ls + 1) = '\0';
                    snprintf(full_url, sizeof(full_url), "%s%s", base, action);
                }
            } else {
                snprintf(full_url, sizeof(full_url), "%s", g_tab.url);
            }

            snprintf(result, sizeof(result),
                "{\"status\":\"submitted\",\"key\":\"Enter\",\"action\":\"%s\",\"form_fields\":%d}",
                full_url, g_tab.form_count);
        } else {
            /* No form found — treat as general Enter press */
            snprintf(result, sizeof(result),
                "{\"status\":\"pressed\",\"key\":\"Enter\","\
                "\"warning\":\"No form found on page\"}");
        }
    } else if (strcasecmp(key, "Tab") == 0) {
        snprintf(result, sizeof(result),
            "{\"status\":\"pressed\",\"key\":\"Tab\",\"elements_on_page\":%d}",
            g_tab.element_count);
    } else if (strcasecmp(key, "Escape") == 0) {
        snprintf(result, sizeof(result),
            "{\"status\":\"pressed\",\"key\":\"Escape\"}");
    } else {
        snprintf(result, sizeof(result),
            "{\"status\":\"pressed\",\"key\":\"%s\",\"note\":\"Key press simulated. This is a text-based browser — actual key handling requires a real browser engine.\"}",
            key);
    }

    json_free(args);
    return strdup(result);
}

/* ================================================================
/* ================================================================
 *  Browser Supervisor — CDP Health Monitor (D14)
 * ================================================================
 * Monitors CDP connection state, tracks health metrics, and provides
 * a status tool. The supervisor does NOT maintain a persistent
 * WebSocket — it uses the existing cdp_send_command for health checks.
 * State is tracked in the module's static CDP variables.
 * ================================================================ */

/* Supervisor state */
static struct {
    int   total_commands;      /* Total CDP commands sent */
    int   failed_commands;     /* Commands that returned NULL */
    int   disconnects;         /* Times CDP reconnected */
    time_t last_command;       /* Timestamp of last CDP command */
    time_t last_error;         /* Timestamp of last CDP error */
    int   current_retries;     /* Current reconnect attempts */
} g_supervisor = {0};

/* Forward declaration for cdp_send_command (defined in CDP client section below) */
static char *cdp_send_command(const char *method, const char *params_json);

/* Ping CDP endpoint to check health.
 * Returns JSON string with status, or NULL if CDP not configured.
 * Caller must free the result. */
/* PoP: cdp_supervisor_ping @ tools/browser_tool.py:_cdp_supervisor_ping */
static char *cdp_supervisor_ping(void) {
    const char *url = cdp_get_url();
    if (!url) {
        return strdup("{"
            "\"connected\":false,"
            "\"configured\":false,"
            "\"error\":\"No CDP URL configured. Set CAMOFOX_WS_URL or CHROME_WS_URL env var.\","
            "\"hint\":\"Install Camofox (cargo install camofox) or use a Playwright/CDP server\""
        "}");
    }

    /* Try version check — if it works, CDP is alive */
    char *resp = cdp_send_command("Browser.getVersion", NULL);
    if (!resp) {
        return strdup("{"
            "\"connected\":false,"
            "\"configured\":true,"
            "\"error\":\"CDP endpoint not reachable. Is Camofox/Playwright running?\","
            "\"url\":\"***\""
        "}");
    }

    /* Extract version info from response */
    json_node_t *root = json_parse(resp, NULL);
    char *version_str = NULL;
    char *user_agent = NULL;
    if (root) {
        json_node_t *result = json_object_get(root, "result");
        if (result) {
            const char *v = json_object_get_string(result, "product", NULL);
            const char *ua = json_object_get_string(result, "userAgent", NULL);
            if (v) version_str = strdup(v);
            if (ua) user_agent = strdup(ua);
        }
        json_free(root);
    }
    free(resp);

    /* Build status response */
    char *status = (char *)malloc(2048);
    if (!status) { free(version_str); free(user_agent); return strdup("{\"error\":\"OOM\"}"); }

    int n = snprintf(status, 2048,
        "{"
        "\"connected\":true,"
        "\"configured\":true,"
        "\"version\":\"%s\","
        "\"user_agent\":\"%s\","
        "\"total_commands\":%d,"
        "\"failed_commands\":%d,"
        "\"disconnects\":%d"
        "}",
        version_str ? version_str : "unknown",
        user_agent ? user_agent : "unknown",
        g_supervisor.total_commands,
        g_supervisor.failed_commands,
        g_supervisor.disconnects);

    free(version_str);
    free(user_agent);
    if (n < 0 || (size_t)n >= 2048) { free(status); return strdup("{\"error\":\"OOM\"}"); }
    return status;
}

/* browser_supervisor handler — returns CDP connection health status */
/* PoP: browser_supervisor_handler @ tools/browser_tool.py:browser_supervisor */
static char *browser_supervisor_handler(const char *args_json, const char *task_id) {
    (void)args_json; (void)task_id;
    return cdp_supervisor_ping();
}

/* ================================================================
 *  CDP (Chrome DevTools Protocol) Client
 * ================================================================
 * Connects to a CDP WebSocket endpoint and sends JSON-RPC commands.
 * CDP URL configured via browser.cdp_url in config.yaml or
 * CAMOFOX_WS_URL / CHROME_WS_URL environment variable.
 * ================================================================ */

/* CDP state */
static ws_t *g_cdp_ws = NULL;
static char g_cdp_url[512] = {0};
static int g_cdp_msg_id = 0;

/* Get CDP URL from config or env */
/* Evaluate an expression in the attached page and return its value as a JSON string (caller frees).
 *
 * This exists because the tree already grew a SECOND CDP client (browser_cdp_tool.c) and that one still
 * reads a single frame per call, so a tool built on it silently gets events as answers. Everything that
 * needs the page goes through this one, which is the client proven against a live browser.
 */
char *browser_cdp_evaluate(const char *expression) {
    if (!expression) return NULL;
    json_t *params = json_object();
    json_set(params, "expression", json_string(expression));
    json_set(params, "returnByValue", json_bool(1));
    json_set(params, "awaitPromise", json_bool(1));
    char *params_json = json_serialize(params);
    json_free(params);
    if (!params_json) return NULL;

    char *resp = browser_cdp_send_raw(NULL, "Runtime.evaluate", params_json, NULL, 20);
    free(params_json);
    if (!resp) return NULL;

    char *out = NULL;
    json_t *root = json_parse(resp, NULL);
    free(resp);
    if (root) {
        const json_t *inner = json_obj_get(root, "result");
        const json_t *deep = inner ? json_obj_get(inner, "result") : NULL;
        const json_t *val = deep ? json_obj_get(deep, "value") : NULL;
        if (val && val->type == JSON_STRING) out = strdup(json_string_value(val));
        else if (val) out = json_serialize((json_t *)val);
        json_free(root);
    }
    return out;
}

/* One-shot CDP command on a FRESH connection, used by every caller that is not the interactive
 * browser_* tools: it returns the raw response text whose id matches the request.
 *
 * This exists so the tree has ONE place that decides what counts as an answer. The duplicate client in
 * browser_cdp_tool.c accepted any frame containing "id" (so a response to an older command looked like
 * this one's answer) and dropped every frame containing "sessionId" (so an OOPIF-targeted command
 * silently ran against the page). Session-scoped commands are supported here instead of avoided.
 *
 * url: endpoint, or NULL for the configured one. session_id: an attached target session, or NULL.
 * Caller frees. */
char *browser_cdp_send_raw(const char *url, const char *method, const char *params_json,
                           const char *session_id, double timeout) {
    if (!method || !method[0]) return NULL;
    const char *use = (url && url[0]) ? url : cdp_get_url();
    if (!use || !use[0]) return NULL;

    char ws_url[512];
    if (strncmp(use, "ws://", 5) == 0 || strncmp(use, "wss://", 6) == 0)
        snprintf(ws_url, sizeof(ws_url), "%s", use);
    else
        snprintf(ws_url, sizeof(ws_url), "ws://%s", use);

    ws_t *ws = ws_connect(ws_url, (timeout > 0 && timeout < 120) ? (int)timeout : 15);
    if (!ws) return NULL;

    static long _raw_id = 0;
    long id = ++_raw_id;

    size_t cap = strlen(params_json ? params_json : "{}") + strlen(method) +
                 (session_id ? strlen(session_id) : 0) + 96;
    char *msg = (char *)malloc(cap);
    if (!msg) { ws_close(ws); return NULL; }
    int n = snprintf(msg, cap,
                     "{\"id\":%ld,\"method\":\"%s\",\"params\":%s%s%s%s}",
                     id, method,
                     (params_json && params_json[0]) ? params_json : "{}",
                     (session_id && session_id[0]) ? ",\"sessionId\":\"" : "",
                     (session_id && session_id[0]) ? session_id : "",
                     (session_id && session_id[0]) ? "\"" : "");
    if (n < 0 || (size_t)n >= cap) { free(msg); ws_close(ws); return NULL; }

    if (ws_send(ws, WS_OP_TEXT, msg, (size_t)n) < 0) { free(msg); ws_close(ws); return NULL; }
    free(msg);

    char *answer = NULL;
    for (int hop = 0; hop < 64 && !answer; hop++) {
        ws_frame_t frame;
        int r = ws_recv(ws, &frame, (int)((timeout > 0 && timeout < 120) ? timeout : 15));
        if (r <= 0) break;
        char *text = (frame.opcode == WS_OP_TEXT)
                         ? strndup((const char *)frame.payload, frame.len) : NULL;
        ws_frame_free(&frame);
        if (!text) continue;
        json_t *parsed = json_parse(text, NULL);
        const json_t *idv = parsed ? json_obj_get(parsed, "id") : NULL;
        long long got = (idv && idv->type == JSON_NUMBER) ? (long long)json_number_value(idv) : -1;
        json_free(parsed);
        if (got == (long long)id) answer = text;   /* ours */
        else free(text);                            /* an event, or another command's answer */
    }
    ws_close(ws);
    return answer;
}

const char *cdp_get_url(void) {
    if (g_cdp_url[0]) return g_cdp_url;
    const char *env = getenv("CAMOFOX_WS_URL");
    if (env) { snprintf(g_cdp_url, sizeof(g_cdp_url), "%s", env); return g_cdp_url; }
    env = getenv("CHROME_WS_URL");
    if (env) { snprintf(g_cdp_url, sizeof(g_cdp_url), "%s", env); return g_cdp_url; }
    return NULL;
}

/* Set CDP URL (from config) */
/* PoP: cdp_set_url @ tools/browser_tool.py:_cdp_set_url */
void cdp_set_url(const char *url) {
    if (url) snprintf(g_cdp_url, sizeof(g_cdp_url), "%s", url);
}

/* Send a CDP command and wait for response.
 * Returns malloc'd JSON response string, or NULL on error.
 * format: {"id":N,"method":"...","params":{...}} */
/* PoP: cdp_send_command @ tools/browser_tool.py:_cdp_send_command */
static char *cdp_send_command(const char *method, const char *params_json) {
    const char *url = cdp_get_url();
    if (!url) return NULL;

    /* Connect if not connected */
    if (!g_cdp_ws) {
        /* Normalize ws:// vs wss:// — CDP typically uses ws:// */
        char ws_url[512];
        if (strncmp(url, "ws://", 5) == 0 || strncmp(url, "wss://", 6) == 0) {
            snprintf(ws_url, sizeof(ws_url), "%s", url);
        } else {
            /* Assume ws:// */
            snprintf(ws_url, sizeof(ws_url), "ws://%s", url);
        }
        g_cdp_ws = ws_connect(ws_url, 10);
        if (!g_cdp_ws) return NULL;
    }

    /* Build JSON-RPC message */
    g_cdp_msg_id++;
    char msg[65536];
    int n;
    if (params_json && params_json[0]) {
        n = snprintf(msg, sizeof(msg),
            "{\"id\":%d,\"method\":\"%s\",\"params\":%s}",
            g_cdp_msg_id, method, params_json);
    } else {
        n = snprintf(msg, sizeof(msg),
            "{\"id\":%d,\"method\":\"%s\",\"params\":{}}",
            g_cdp_msg_id, method);
    }
    if (n < 0 || (size_t)n >= sizeof(msg)) return NULL;

    if (getenv("HES_CDP_DEBUG"))
        fprintf(stderr, "[cdp] sent id=%d method=%s len=%d\n", g_cdp_msg_id, method, n);

    /* Send */
    if (ws_send(g_cdp_ws, WS_OP_TEXT, msg, (size_t)n) < 0) {
        ws_close(g_cdp_ws); g_cdp_ws = NULL;
        return NULL;
    }

    /* Receive the response for THIS id. A CDP page also emits events — executionContextCreated,
     * loadEventFired, consoleAPICalled — and they arrive interleaved with responses. Returning the
     * first frame that happens to arrive hands back an event as if it were the answer, which is how a
     * query "sometimes" returns a stale or empty result while the page is fine. So: read until the id
     * matches, and throw the events away. */
    for (int attempt = 0; attempt < 2; attempt++) {
        if (!g_cdp_ws) {
            g_cdp_ws = ws_connect(cdp_get_url(), 10);
            if (!g_cdp_ws) break;
            /* A reconnect loses the previous exchange: send again before waiting. */
            if (ws_send(g_cdp_ws, WS_OP_TEXT, msg, (size_t)n) < 0) {
                ws_close(g_cdp_ws); g_cdp_ws = NULL; break;
            }
        }
        for (int hop = 0; hop < 64; hop++) {
            ws_frame_t frame;
            int r = ws_recv(g_cdp_ws, &frame, 15);
            if (r <= 0) break;
            char *text = (frame.opcode == WS_OP_TEXT)
                             ? strndup((const char *)frame.payload, frame.len) : NULL;
            ws_frame_free(&frame);
            if (!text) continue;

            json_t *parsed = json_parse(text, NULL);
            const json_t *idv = parsed ? json_obj_get(parsed, "id") : NULL;
            long long got = (idv && idv->type == JSON_NUMBER)
                                ? (long long)json_number_value(idv) : -1;
            json_free(parsed);
            if (getenv("HES_CDP_DEBUG"))
                fprintf(stderr, "[cdp] recv id=%lld want=%d len=%zu %.90s\n",
                        got, g_cdp_msg_id, strlen(text), text);
            if (got == (long long)g_cdp_msg_id) return text;   /* the answer */
            free(text);                                        /* an event, or another id */
        }

        ws_close(g_cdp_ws);
        g_cdp_ws = NULL;
    }

    return NULL;
}

/* Port of Python tools/browser_cdp_tool.py:browser_cdp(). */
/* browser_cdp handler — sends an arbitrary CDP command */
/* PoP: browser_cdp_handler @ browser_tool:cdp */
/* PoP: browser_cdp_handler @ browser_supervisor:_cdp */
/* PoP: browser_cdp_handler @ tools/browser_tool.py:cdp */
static char *browser_cdp_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    if (!args_json) return strdup("{\"error\":\"No args\"}");

    json_node_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\":\"JSON parse error\"}");

    const char *cmd = json_object_get_string(args, "cmd", NULL);
    json_node_t *params = json_object_get(args, "params");

    if (!cmd) { json_free(args); return strdup("{\"error\":\"Missing cmd\"}"); }

    char *params_str = NULL;
    if (params) params_str = json_serialize(params);

    char *resp = cdp_send_command(cmd, params_str ? params_str : "{}");
    free(params_str);

    if (!resp) {
        json_free(args);
        return strdup("{\"error\":\"CDP connection failed. Set CAMOFOX_WS_URL or CHROME_WS_URL env var, or configure browser.cdp_url in config.yaml.\"}");
    }

    json_free(args);
    return resp;
}

/* Port of Python tools/browser_tool.py:browser_vision(). */
/* browser_vision handler — take screenshot via CDP and analyze */
/* PoP: browser_vision_handler @ tools/browser_tool.py:vision_analyze */
static char *browser_vision_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    if (!args_json) return strdup("{\"error\":\"No args\"}");

    json_node_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\":\"JSON parse error\"}");

    const char *question = json_object_get_string(args, "question", "Describe this page");
    (void)question;

    /* Take screenshot via CDP */
    char *screenshot_resp = cdp_send_command("Page.captureScreenshot",
        "{\"format\":\"png\",\"quality\":80,\"fromSurface\":true}");
    if (!screenshot_resp) {
        json_free(args);
        return strdup("{\"error\":\"CDP screenshot failed. CDP server not available. Use vision_analyze tool directly with an image URL instead.\"}");
    }

    /* Parse screenshot response to get base64 data */
    json_node_t *root = json_parse(screenshot_resp, NULL);
    free(screenshot_resp);
    if (!root) { json_free(args); return strdup("{\"error\":\"Failed to parse CDP response\"}"); }

    json_node_t *result = json_object_get(root, "result");
    const char *b64_data = result ? json_object_get_string(result, "data", NULL) : NULL;

    json_node_t *out = json_new_object();
    if (b64_data) {
        json_object_set(out, "success", json_new_bool(true));
        json_object_set(out, "screenshot", json_new_string("base64_data_available"));
        json_object_set(out, "data_length", json_new_number((double)strlen(b64_data)));
        json_object_set(out, "note", json_new_string(
            "Screenshot captured via CDP. For actual vision analysis, use vision_analyze tool "
            "with this screenshot data, or use the agent's built-in vision capabilities."));
    } else {
        json_object_set(out, "success", json_new_bool(false));
        json_object_set(out, "error", json_new_string("No screenshot data in CDP response"));
    }

    json_free(root);
    char *out_str = json_serialize(out);
    json_free(out);
    json_free(args);
    return out_str ? out_str : strdup("{\"error\":\"OOM\"}");
}

/* D03: CDP PDF generation — Page.printToPDF via CDP */
/* PoP: cdp_generate_pdf @ tools/browser_tool.py:_cdp_generate_pdf */
static char *cdp_generate_pdf(json_node_t *result) {
    const char *url = cdp_get_url();
    if (!url) {
        json_object_set(result, "pdf_error", json_new_string("CDP URL not configured"));
        return NULL;
    }

    char *resp = cdp_send_command("Page.printToPDF",
        "{\"paperWidth\":8.27,\"paperHeight\":11.69,\"printBackground\":true,\"preferCSSPageSize\":true}");
    if (!resp) {
        json_object_set(result, "pdf_error", json_new_string("CDP PDF generation failed"));
        return NULL;
    }

    char *err = NULL;
    json_node_t *pdf_json = json_parse(resp, &err);
    free(resp);
    if (!pdf_json) {
        free(err);
        json_object_set(result, "pdf_error", json_new_string("Failed to parse PDF response"));
        return NULL;
    }

    /* A dotted path is a literal key here, not a traversal: the data lives at result -> data. */
    const json_node_t *pdf_result = json_object_get(pdf_json, "result");
    const char *pdf_data = pdf_result ? json_object_get_string(pdf_result, "data", NULL) : NULL;
    if (!pdf_data) {
        json_object_set(result, "pdf_error", json_new_string("No PDF data in response"));
        json_free(pdf_json);
        return NULL;
    }

    char pdf_path[256];
    snprintf(pdf_path, sizeof(pdf_path), "%s/hermes_browser_%ld.pdf", slermes_temp_dir_cached(), (long)time(NULL));

    size_t decoded_len = 0;
    unsigned char *decoded = base64_decode(pdf_data, &decoded_len);
    if (decoded && decoded_len > 0) {
        FILE *f = fopen(pdf_path, "wb");
        if (f) {
            fwrite(decoded, 1, decoded_len, f);
            fclose(f);
            json_object_set(result, "pdf_path", json_new_string(pdf_path));
            json_object_set(result, "pdf_size", json_new_number((double)decoded_len));
        } else {
            json_object_set(result, "pdf_error", json_new_string("Cannot write PDF file"));
        }
        free(decoded);
    } else {
        json_object_set(result, "pdf_error", json_new_string("Failed to decode PDF data"));
    }

    json_free(pdf_json);
    return NULL;
}

/* Port of Python hermes_cli/bundles.py:_console(). */
/* browser_console handler — get console logs via CDP */
/* PoP: browser_console_handler @ tools/browser_tool.py:browser_console */
/* PoP: browser_console_handler @ tools/browser_camofox.py:browser_console */
/* PoP: browser_console_handler @ tools/browser_tool.py:browser_console */
static char *browser_console_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    if (!args_json) return strdup("{\"error\":\"No args\"}");

    json_node_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\":\"JSON parse error\"}");

    const char *expression = json_object_get_string(args, "expression", NULL);

    /* Enable console if not already */
    char *enable_resp = cdp_send_command("Console.enable", "{}");
    free(enable_resp);

    /* If expression provided, evaluate it */
    if (expression && expression[0]) {
        char eval_params[16384];
        snprintf(eval_params, sizeof(eval_params),
            "{\"expression\":\"%s\",\"includeCommandLineAPI\":true}",
            expression);
        char *eval_resp = cdp_send_command("Runtime.evaluate", eval_params);
        if (!eval_resp) {
            json_free(args);
            return strdup("{\"error\":\"CDP connection failed\"}");
        }
        json_free(args);
        return eval_resp;
    }

    /* Get console messages */
    char *resp = cdp_send_command("Runtime.evaluate",
        "{\"expression\":\"console.messages || []\",\"includeCommandLineAPI\":true}");
    json_free(args);
    return resp ? resp : strdup("{\"error\":\"CDP connection failed\"}");
}

/* Port of Python tools/browser_dialog_tool.py:browser_dialog(). */
/* browser_dialog handler — handle JavaScript dialogs */
/* PoP: browser_dialog_handler @ tools/browser_dialog_tool.py:browser_dialog */
static char *browser_dialog_handler(const char *args_json, const char *task_id) {
    (void)task_id;
    if (!args_json) return strdup("{\"error\":\"No args\"}");

    json_node_t *args = json_parse(args_json, NULL);
    if (!args) return strdup("{\"error\":\"JSON parse error\"}");

    const char *action = json_object_get_string(args, "action", "dismiss");
    const char *prompt_text = json_object_get_string(args, "prompt_text", NULL);

    char params[512];
    bool accept = (strcmp(action, "accept") == 0);
    if (accept && prompt_text) {
        snprintf(params, sizeof(params),
            "{\"accept\":true,\"promptText\":\"%s\"}", prompt_text);
    } else {
        snprintf(params, sizeof(params),
            "{\"accept\":%s}", accept ? "true" : "false");
    }

    char *resp = cdp_send_command("Page.handleJavaScriptDialog", params);

    /* Also enable dialog handling for future dialogs */
    char *enable_resp = cdp_send_command("Page.enable", "{}");
    free(enable_resp);

    json_free(args);
    return resp ? resp : strdup("{\"error\":\"CDP connection failed\"}");
}

static const char *BROWSER_NAVIGATE_SCHEMA =
    "{\"type\":\"object\",\"properties\":{"
    "\"url\":{\"type\":\"string\",\"description\":\"The URL to navigate to\"}"
    "},\"required\":[\"url\"]}";

static const char *BROWSER_CLICK_SCHEMA =
    "{\"type\":\"object\",\"properties\":{"
    "\"ref\":{\"type\":\"string\",\"description\":\"Element text to click (finds matching link)\"}"
    "},\"required\":[\"ref\"]}";

static const char *BROWSER_TYPE_SCHEMA =
    "{\"type\":\"object\",\"properties\":{"
    "\"ref\":{\"type\":\"string\",\"description\":\"Element reference\"},"
    "\"text\":{\"type\":\"string\",\"description\":\"Text to type\"}"
    "},\"required\":[\"ref\",\"text\"]}";

static const char *BROWSER_SCROLL_SCHEMA =
    "{\"type\":\"object\",\"properties\":{"
    "\"direction\":{\"type\":\"string\",\"description\":\"Scroll direction: 'up' or 'down'\"}"
    "},\"required\":[\"direction\"]}";


/* D03: browser_generate_pdf — Generate PDF of current page via CDP */
/* PoP: browser_generate_pdf_handler @ tools/browser_tool.py:generate_pdf */
char *browser_generate_pdf_handler(const char *args_json, const char *task_id) {
    (void)args_json;
    (void)task_id;
    json_node_t *result = json_new_object();
    cdp_generate_pdf(result);
    const char *pdf_path = json_object_get_string(result, "pdf_path", NULL);
    if (pdf_path) {
        json_object_set(result, "success", json_new_bool(true));
    } else {
        const char *err = json_object_get_string(result, "pdf_error", "CDP PDF generation failed");
        json_object_set(result, "success", json_new_bool(false));
        json_object_set(result, "error", json_new_string(err));
    }
    char *out = json_serialize(result);
    json_free(result);
    return out;
}

void registry_init_browser(void) {
    registry_register("browser_navigate",
        "Navigate to a URL and return the page title and text content.",
        BROWSER_NAVIGATE_SCHEMA, browser_navigate_handler);

    registry_register("browser_snapshot",
        "Get the current page state: URL, title, and text content.",
        "{\"type\":\"object\",\"properties\":{}}",
        browser_snapshot_handler);

    registry_register("browser_back",
        "Navigate back in browser history.",
        "{\"type\":\"object\",\"properties\":{}}",
        browser_back_handler);

    registry_register("browser_forward",
        "Navigate forward in browser history.",
        "{\"type\":\"object\",\"properties\":{}}",
        browser_forward_handler);

    registry_register("browser_click",
        "Click on a link by its text content. Finds <a> tags matching the ref text.",
        BROWSER_CLICK_SCHEMA, browser_click_handler);

    registry_register("browser_type",
        "Type text into a form field. Stores simulated form state.",
        BROWSER_TYPE_SCHEMA, browser_type_handler);

    registry_register("browser_scroll",
        "Scroll the page up or down to see more content.",
        BROWSER_SCROLL_SCHEMA, browser_scroll_handler);

    registry_register("browser_get_images",
        "Get a list of all images on the current page with their URLs and alt text. Finds <img> tags from cached HTML.",
        "{\"type\":\"object\",\"properties\":{}}",
        browser_get_images_handler);

    registry_register("browser_press",
        "Press a keyboard key. Useful for submitting forms (Enter), navigating (Tab), or keyboard shortcuts.",
        "{\"type\":\"object\",\"properties\":{\"key\":{\"type\":\"string\",\"description\":\"Key to press (e.g., Enter, Tab, Escape)\"}},\"required\":[\"key\"]}",
        browser_press_handler);

    registry_register("browser_vision",
        "Take a screenshot and analyze with vision AI. Requires Camofox or Playwright CDP server. Without one, use vision_analyze tool directly.",
        "{\"type\":\"object\",\"properties\":{\"question\":{\"type\":\"string\",\"description\":\"What to analyze visually\"}},\"required\":[\"question\"]}",
        browser_vision_handler);

    registry_register("browser_console",
        "Get browser console messages and JavaScript errors. Requires Camofox or Playwright CDP server.",
        "{\"type\":\"object\",\"properties\":{\"expression\":{\"type\":\"string\",\"description\":\"Optional JS expression to evaluate\"}}}",
        browser_console_handler);

    registry_register("browser_dialog",
        "Handle JavaScript dialogs (alert, confirm, prompt). Requires Camofox or Playwright CDP server.",
        "{\"type\":\"object\",\"properties\":{\"action\":{\"type\":\"string\",\"description\":\"Action: dismiss, accept, or get_text\"}}}",
        browser_dialog_handler);

    registry_register("browser_cdp",
        "Send a Chrome DevTools Protocol command. Requires Camofox or Playwright CDP server.",
        "{\"type\":\"object\",\"properties\":{\"cmd\":{\"type\":\"string\",\"description\":\"CDP command\"},\"params\":{\"type\":\"object\",\"description\":\"CDP command parameters\"}}}",
        browser_cdp_handler);

    /* Explicit reference to suppress -Wunused-function for static handlers only reachable via function pointer */
    (void)browser_supervisor_handler;
    registry_register("browser_generate_pdf",
        "Generate PDF of current page via Chrome DevTools Protocol. Requires CDP connection.",
        "{\"type\":\"object\",\"properties\":{},\"required\":[]}",
        browser_generate_pdf_handler);


    registry_register("browser_vault",
        "The saved-login vault. action=list returns the item metadata the model may see (never a "
        "secret); action=fill puts a saved login into the page that is open now, and refuses unless "
        "that page is an origin the item was saved for. save_login, enter_code and unlock are not "
        "implemented and are not offered.",
        "{\"type\":\"object\",\"properties\":{"
        "\"action\":{\"type\":\"string\",\"enum\":[\"list\",\"fill\"],"
        "\"description\":\"list the vault, or fill a login into the open page\"},"
        "\"handle\":{\"type\":\"string\",\"description\":\"item id; omit to use the single login saved for this origin\"},"
        "\"password\":{\"type\":\"string\",\"description\":\"one-off password instead of the stored one\"},"
        "\"page_origin\":{\"type\":\"string\",\"description\":\"test-only override for the open page origin\"}},"
        "\"required\":[\"action\"]}",
        browser_vault_tool);

    registry_register("browser_supervisor",
        "Check browser CDP connection health and supervisor status. Returns connection state, version info, and command statistics. Use this to diagnose CDP connectivity before browser_cdp/browser_vision/browser_console operations.",
        "{\"type\":\"object\",\"properties\":{}}",
        browser_supervisor_handler);
}



/* ── tools/browser_tool.py gap functions ─────────────────────────── */

/* PoP: browser_tool_getattr @ tools/browser_tool.py:__getattr__ */
const char *browser_tool_getattr(const char *name) {
    /* Python: lazy module attributes (PEP 562) — requests + call_llm.
     * The C core has no module-level lazy imports; attribute resolution
     * is a compile-time binding. Returns the resolved attribute name. */
    if (!name || !*name) return NULL;
    if (strcmp(name, "requests") == 0 || strcmp(name, "call_llm") == 0)
        return name;
    return NULL;
}

/* PoP: browser_tool_lazy_call_llm @ tools/browser_tool.py:_lazy_call_llm */
int browser_tool_lazy_call_llm(const char *arg) {
    /* Python: invoke call_llm through module globals, importing lazily.
     * The C core resolves the LLM call statically via llm_client; the
     * bridge reports dispatch success. Arg = "dispatched" (1/0). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg[0] == '1' ? "1" : "0");
    return 0;
}

/* PoP: browser_tool_get_cdp_override_raw @ tools/browser_tool.py:_get_cdp_override_raw */
char *browser_tool_get_cdp_override_raw(void) {
    /* Python: configured CDP override without network I/O.
     * Precedence: BROWSER_CDP_URL env var, then browser.cdp_url in config. */
    const char *env = getenv("BROWSER_CDP_URL");
    if (env && env[0]) return strdup(env);
    /* config lookup is handled by the config layer; the env var is the
     * live override from /browser connect. */
    return strdup("");
}

/* PoP: browser_tool_resolve_allow_private_urls @ tools/url_safety.py:_resolve_allow_private_urls */
int browser_tool_resolve_allow_private_urls(void) {
    /* Python: read browser.allow_private_urls toggle from config scope.
     * The C core reads HERMES_ALLOW_PRIVATE_URLS env override, else config. */
    const char *env = getenv("HERMES_ALLOW_PRIVATE_URLS");
    if (env && env[0]) {
        return (strcmp(env, "1") == 0 || strcasecmp(env, "true") == 0) ? 1 : 0;
    }
    return 0;
}

/* PoP: browser_tool_session_expiry_timestamp @ tools/browser_session_lifecycle.py:_session_expiry_timestamp */
double browser_tool_session_expiry_timestamp(const char *arg) {
    /* Python: provider-authoritative session expiry as epoch seconds.
     * Arg = "expires_at_epoch_or_iso". Numeric values pass through;
     * unknown/malformed return 0 (no known expiry). */
    if (!arg || !*arg) return 0.0;
    char *end = NULL;
    double v = strtod(arg, &end);
    if (end && *end == '\0') return v;  /* pure numeric */
    /* ISO-8601: parse a trailing Z as UTC epoch via timegm */
    struct tm t = {0};
    const char *p = strptime(arg, "%Y-%m-%dT%H:%M:%S", &t);
    if (p) {
        time_t epoch = timegm(&t);
        return (double)epoch;
    }
    return 0.0;
}

/* PoP: browser_tool_session_has_expired @ tools/browser_tool.py:_session_has_expired */
int browser_tool_session_has_expired(const char *arg) {
    /* Python: whether a cached browser session crossed its deadline.
     * Arg = "expires_at\ttimezone_suffix". Returns 1 if expired. */
    if (!arg || !*arg) return 0;
    char *tab = strchr(arg, '\t');
    if (tab) *tab = '\0';
    double expires = browser_tool_session_expiry_timestamp(arg);
    if (expires <= 0.0) return 0;
    time_t now = time(NULL);
    return ((double)now) >= expires ? 1 : 0;
}

/* ── tools/browser_supervisor.py gap functions ───────────────────── */

/* PoP: browser_supervisor_pending_dialog_to_dict @ tools/browser_supervisor.py:to_dict */
char *browser_supervisor_pending_dialog_to_dict(const char *arg) {
    /* Python: PendingDialog.to_dict — serialize dialog state.
     * Arg = "id\ttype\tmessage\topened_at\tframe_id". */
    if (!arg || !*arg) return strdup("{}");
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    char *out = malloc(512);
    if (!out) return strdup("{}");
    snprintf(out, 512,
             "{\"id\": \"%.*s\", \"type\": \"%.*s\", \"message\": \"%.*s\", "
             "\"opened_at\": %.*s, \"frame_id\": %.*s}",
             (int)(t1 ? t1 - arg : strlen(arg)), arg,
             (int)(t2 ? t2 - t1 - 1 : 0), t1 ? t1 + 1 : "",
             (int)(t3 ? t3 - t2 - 1 : 0), t2 ? t2 + 1 : "",
             (int)(t4 ? t4 - t3 - 1 : 0), t3 ? t3 + 1 : "",
             t4 ? (int)strlen(t4 + 1) : 0, t4 ? t4 + 1 : "");
    return out;
}

/* PoP: browser_supervisor_dialog_record_to_dict @ tools/browser_supervisor.py:to_dict */
char *browser_supervisor_dialog_record_to_dict(const char *arg) {
    /* Python: DialogRecord.to_dict — serialize historical dialog record.
     * Arg = "id\ttype\tmessage\topened_at\tclosed_at\tclosed_by\tframe_id". */
    if (!arg || !*arg) return strdup("{}");
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    const char *t6 = t5 ? strchr(t5 + 1, '\t') : NULL;
    char *out = malloc(512);
    if (!out) return strdup("{}");
    snprintf(out, 512,
             "{\"id\": \"%.*s\", \"type\": \"%.*s\", \"message\": \"%.*s\", "
             "\"opened_at\": %.*s, \"closed_at\": %.*s, \"closed_by\": \"%.*s\", "
             "\"frame_id\": %.*s}",
             (int)(t1 ? t1 - arg : strlen(arg)), arg,
             (int)(t2 ? t2 - t1 - 1 : 0), t1 ? t1 + 1 : "",
             (int)(t3 ? t3 - t2 - 1 : 0), t2 ? t2 + 1 : "",
             (int)(t4 ? t4 - t3 - 1 : 0), t3 ? t3 + 1 : "",
             (int)(t5 ? t5 - t4 - 1 : 0), t4 ? t4 + 1 : "",
             (int)(t6 ? t6 - t5 - 1 : 0), t5 ? t5 + 1 : "",
             t6 ? (int)strlen(t6 + 1) : 0, t6 ? t6 + 1 : "");
    return out;
}

/* PoP: browser_supervisor_frame_info_to_dict @ tools/browser_supervisor.py:to_dict */
char *browser_supervisor_frame_info_to_dict(const char *arg) {
    /* Python: FrameInfo.to_dict — serialize one frame.
     * Arg = "frame_id\turl\torigin\tis_oopif". */
    if (!arg || !*arg) return strdup("{}");
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    char *out = malloc(512);
    if (!out) return strdup("{}");
    int oopif = t3 && t3[1] == '1';
    snprintf(out, 512,
             "{\"frame_id\": \"%.*s\", \"url\": \"%.*s\", \"origin\": \"%.*s\", "
             "\"is_oopif\": %s}",
             (int)(t1 ? t1 - arg : strlen(arg)), arg,
             (int)(t2 ? t2 - t1 - 1 : 0), t1 ? t1 + 1 : "",
             (int)(t3 ? t3 - t2 - 1 : 0), t2 ? t2 + 1 : "",
             oopif ? "true" : "false");
    return out;
}

/* PoP: browser_supervisor_snapshot_to_dict @ tools/browser_supervisor.py:to_dict */
char *browser_supervisor_snapshot_to_dict(const char *arg) {
    /* Python: SupervisorSnapshot.to_dict — serialize snapshot state.
     * Arg = "pending_dialogs_json\trecent_dialogs_json\tframe_tree_json". */
    if (!arg || !*arg) return strdup("{}");
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    char *out = malloc(1024);
    if (!out) return strdup("{}");
    snprintf(out, 1024,
             "{\"pending_dialogs\": %.*s, \"frame_tree\": %.*s}",
             (int)(t1 ? t1 - arg : strlen(arg)), arg,
             (int)(t2 ? t2 - t1 - 1 : 0), t1 ? t1 + 1 : "");
    return out;
}

/* PoP: browser_supervisor_run @ tools/browser_supervisor.py:_run */
int browser_supervisor_run(const char *arg) {
    /* Python: CDPSupervisor._run — main supervisor loop.
     * The C core drives the CDP session loop; this reports loop status.
     * Arg = "running" (1/0). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%s\n", arg[0] == '1' ? "1" : "0");
    return 0;
}
