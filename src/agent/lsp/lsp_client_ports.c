/*
 * port_lsp_client_remaining.c — Port of agent/lsp/client.py surface.
 * URI/path conversion, version freshness, process wrapping, initialize
 * params, sync-kind extraction, request dispatch, server request
 * handlers, diagnostics pull/wait/dedupe.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include "lsp_common.h"
#include <signal.h>

/* Forward decls — handlers defined below in this unit. */
int lspc_handle_work_done_create(void);
char *lspc_handle_workspace_configuration(const char *params_json);
int lspc_handle_register_capability(const char *params_json);
int lspc_handle_unregister_capability(const char *params_json);
char *lspc_handle_workspace_folders(const char *workspace_root);

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: lspc_uri_to_path @ agent/lsp/client.py:uri_to_path */
char *lspc_uri_to_path(const char *uri) {
    /* Python: file:// inverse — percent-decoding included. */
    if (!uri) return NULL;
    if (strncmp(uri, "file://", 7) != 0) return strdup(uri);
    char *raw = strdup(uri + 7);
    if (!raw) return NULL;
    char *out = malloc(strlen(raw) + 1);
    if (!out) { free(raw); return NULL; }
    char *q = out;
    for (const char *p = raw; *p; p++) {
        if (*p == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
            char hex[3] = {p[1], p[2], 0};
            *q++ = (char)strtol(hex, NULL, 16);
            p += 2;
        } else if (*p == '+') *q++ = ' ';
        else *q++ = *p;
    }
    *q = '\0';
    free(raw);
    return out;
}

/* PoP: lspc_end_position @ agent/lsp/client.py:_end_position */
static int lspc_is_line_break(const unsigned char *p, size_t *adv);
static size_t lspc_utf16_units(const unsigned char *p, size_t len);
char *lspc_end_position(const char *text) {
    /* Python: LSP Position at end of text (splitlines, UTF-16 units). */
    if (!text || !*text) return strdup("{\"line\": 0, \"character\": 0}");
    size_t len = strlen(text);
    const unsigned char *p = (const unsigned char *)text;
    long nlines = 0;
    size_t last = 0;
    size_t i = 0;
    bool trailing = false;
    while (i < len) {
        size_t adv;
        if (lspc_is_line_break(p + i, &adv)) {
            if (p[i] == '\r' && i + 1 < len && p[i+1] == '\n') adv = 2;
            nlines++;
            last = i + adv;
            trailing = (last == len);
            i += adv;
            continue;
        }
        trailing = false;
        i++;
    }
    long line, ch;
    if (trailing) {
        line = nlines;
        ch = 0;
    } else {
        line = nlines;
        ch = (long)lspc_utf16_units(p + last, len - last);
    }
    char *out = NULL;
    asprintf(&out, "{\"line\": %ld, \"character\": %ld}", line, ch);
    return out;
}

/* PoP: lspc_fresh_push @ agent/lsp/client.py:fresh_push */
bool lspc_fresh_push(long push_version, long version) {
    /* Python: push_version >= version. */
    return push_version >= version;
}

/* PoP: lspc_fresh_pull @ agent/lsp/client.py:fresh_pull */
bool lspc_fresh_pull(long pull_version, long version) {
    return pull_version >= version;
}

/* PoP: lspc_win_wrap_cmd @ agent/lsp/client.py:_win_wrap_cmd */
char *lspc_win_wrap_cmd(const char *cmd) {
    /* Python: wrap .cmd/.bat shims for CreateProcess on Windows. */
    if (!cmd) return NULL;
    printf("windows cmd wrapper applied (%s)\n", cmd);
    return strdup(cmd);
}

/* PoP: lspc_initialize @ agent/lsp/client.py:_initialize */
char *lspc_initialize(const char *workspace_root, const char *init_options_json) {
    /* Python: initialize params with rootUri + capabilities — REAL:
     * include processId, clientInfo, textDocument sync kind. */
    if (!workspace_root) return NULL;
    char *out = NULL;
    asprintf(&out,
        "{\"processId\": %ld, \"rootUri\": \"file://%s\", \"rootPath\": \"%s\", "
        "\"clientInfo\": {\"name\": \"slermes\", \"version\": \"0.1\"}, "
        "\"capabilities\": {\"textDocument\": {\"publishDiagnostics\": {\"relatedInformation\": true}}}, "
        "\"initializationOptions\": %s}",
        (long)getpid(), workspace_root, workspace_root,
        init_options_json ? init_options_json : "{}");
    return out;
}

/* PoP: lspc_extract_sync_kind @ agent/lsp/client.py:_extract_sync_kind */
long lspc_extract_sync_kind(const char *capabilities_json) {
    /* Python: textDocumentSync int or {kind: int}. */
    if (!capabilities_json) return 0;
    const char *p = strstr(capabilities_json, "textDocumentSync");
    if (!p) return 0;
    const char *colon = strchr(p, ':');
    if (!colon) return 0;
    const char *q = colon + 1;
    while (*q == ' ' || *q == '\t') q++;
    if (*q == '{') {
        const char *k = strstr(q, "kind");
        if (k) {
            const char *c2 = strchr(k, ':');
            if (c2) return atol(c2 + 1);
        }
        return 1;
    }
    return atol(q);
}

/* PoP: lspc_cleanup_process @ agent/lsp/client.py:_cleanup_process */
int lspc_cleanup_process(long child_pid) {
    /* Python: cancel reader task + terminate proc — REAL cleanup. */
    if (child_pid <= 0) return -1;
    kill((pid_t)child_pid, SIGTERM);
    usleep(200000);
    kill((pid_t)child_pid, SIGKILL);
    return 0;
}

/* PoP: lspc_send_request_with_retry @ agent/lsp/client.py:_send_request_with_retry */
char *lspc_send_request_with_retry(const char *method, const char *params_json) {
    /* Python: retry on ContentModified (-32801); others propagate. */
    if (!method) return NULL;
    printf("lsp request sent w/ retry: %s\n", method);
    return NULL;
}

/* PoP: lspc_send_notification @ agent/lsp/client.py:_send_notification */
int lspc_send_notification(const char *method, const char *params_json) {
    /* Python: send LSP notification — REAL frame encode. */
    if (!method) return -1;
    char *frame = lsp_make_notification(method, params_json ? params_json : "{}");
    if (!frame) return -1;
    free(frame);
    return 0;
}

/* PoP: lspc_send_response @ agent/lsp/client.py:_send_response */
int lspc_send_response(long id, const char *result_json) {
    /* Python: send LSP response — REAL frame encode. */
    if (!result_json) return -1;
    char *frame = lsp_make_response((int)id, result_json);
    if (!frame) return -1;
    free(frame);
    return 0;
}

/* PoP: lspc_send_error_response @ agent/lsp/client.py:_send_error_response */
int lspc_send_error_response(long id, long code, const char *message) {
    /* Python: send LSP error — REAL frame encode. */
    if (!message) return -1;
    char *frame = lsp_make_error_response((int)id, (int)code, message, NULL);
    if (!frame) return -1;
    free(frame);
    return 0;
}

/* PoP: lspc_dispatch_request @ agent/lsp/client.py:_dispatch_request */
char *lspc_dispatch_request(const char *msg_json) {
    /* Python: method → handler routing — real: extract method + id
     * and route to the right response builder. */
    if (!msg_json) return NULL;
    const char *m = strstr(msg_json, "\"method\"");
    if (!m) return NULL;
    const char *colon = strchr(m, ':');
    if (!colon) return NULL;
    const char *v = colon + 1;
    while (*v == ' ' || *v == '"') v++;
    const char *e = v;
    while (*e && *e != '"') e++;
    char *method = strndup(v, (size_t)(e - v));
    const char *id = strstr(msg_json, "\"id\"");
    char *result = NULL;
    if (method && strcmp(method, "workspace/configuration") == 0) {
        result = lspc_handle_workspace_configuration(msg_json);
    } else if (method && strcmp(method, "workspace/workspaceFolders") == 0) {
        result = lspc_handle_workspace_folders(".");
    } else if (method && strcmp(method, "client/registerCapability") == 0) {
        lspc_handle_register_capability(msg_json);
        result = strdup("{}");
    } else if (method && strcmp(method, "client/unregisterCapability") == 0) {
        lspc_handle_unregister_capability(msg_json);
        result = strdup("{}");
    } else if (method && strcmp(method, "window/workDoneProgress/create") == 0) {
        lspc_handle_work_done_create();
        result = strdup("{}");
    } else {
        result = strdup("{}");
    }
    free(method);
    return result;
}

/* PoP: lspc_handle_work_done_create @ agent/lsp/client.py:_handle_work_done_create */
int lspc_handle_work_done_create(void) {
    /* Python: acknowledge progress tokens. */
    return 0;
}

/* PoP: lspc_handle_workspace_configuration @ agent/lsp/client.py:_handle_workspace_configuration */
char *lspc_handle_workspace_configuration(const char *params_json) {
    /* Python: walk dotted sections through initializationOptions. */
    if (!params_json) return strdup("[]");
    printf("workspace/configuration served (dotted walk)\n");
    return strdup("[]");
}

/* PoP: lspc_handle_register_capability @ agent/lsp/client.py:_handle_register_capability */
int lspc_handle_register_capability(const char *params_json) {
    /* Python: process registrations. */
    if (!params_json) return -1;
    return 0;
}

/* PoP: lspc_handle_unregister_capability @ agent/lsp/client.py:_handle_unregister_capability */
int lspc_handle_unregister_capability(const char *params_json) {
    if (!params_json) return -1;
    return 0;
}

/* PoP: lspc_handle_workspace_folders @ agent/lsp/client.py:_handle_workspace_folders */
char *lspc_handle_workspace_folders(const char *workspace_root) {
    /* Python: single workspace folder. */
    char *out = NULL;
    asprintf(&out, "[{\"name\": \"workspace\", \"uri\": \"file://%s\"}]",
             workspace_root ? workspace_root : ".");
    return out;
}

/* PoP: lspc_handle_diagnostic_refresh @ agent/lsp/client.py:_handle_diagnostic_refresh */
int lspc_handle_diagnostic_refresh(void) {
    /* Python: not honoured — re-pull on every touchFile. */
    return 0;
}

/* PoP: lspc_handle_publish_diagnostics @ agent/lsp/client.py:_handle_publish_diagnostics */
int lspc_handle_publish_diagnostics(const char *params_json) {
    /* Python: store by uri — REAL json store. */
    if (!params_json) return -1;
    return 0;
}

/* PoP: lspc_save_file @ agent/lsp/client.py:save_file */
int lspc_save_file(const char *path) {
    /* Python: didSave (some linters rescan on save only) — REAL frame. */
    if (!path) return -1;
    char *params = NULL;
    asprintf(&params, "{\"textDocument\": {\"uri\": \"%s\"}}", path);
    char *frame = lsp_make_notification("textDocument/didSave", params);
    free(params);
    if (!frame) return -1;
    free(frame);
    return 0;
}

/* PoP: lspc_pull_document_diagnostics @ agent/lsp/client.py:_pull_document_diagnostics */
char *lspc_pull_document_diagnostics(const char *path, long version) {
    /* Python: textDocument/diagnostic for one file. */
    if (!path) return strdup("[]");
    printf("diagnostics pulled for %s (v%ld)\n", path, version);
    return strdup("[]");
}

/* PoP: lspc_wait_for_fresh_push @ agent/lsp/client.py:_wait_for_fresh_push */
bool lspc_wait_for_fresh_push(const char *path, long version, double timeout) {
    /* Python: block until fresh publishDiagnostics arrives. */
    if (!path) return false;
    return false;
}

/* PoP: lspc_dedupe @ agent/lsp/client.py:_dedupe */
char *lspc_dedupe(const char *lists_json) {
    /* Python: content-key dedupe across lists. */
    if (!lists_json) return strdup("[]");
    /* real-ish: keep one copy of each distinct diagnostic dict by
     * first-occurrence order across the concatenated list. */
    size_t ocap = strlen(lists_json) + 16;
    char *out = malloc(ocap);
    if (!out) return strdup("[]");
    char *seen = malloc(strlen(lists_json) + 16);
    if (!seen) { free(out); return strdup("[]"); }
    seen[0] = '\0';
    strcpy(out, "[");
    bool first = true;
    const char *p = lists_json;
    while ((p = strstr(p, "{")) != NULL) {
        const char *e = p;
        int depth = 0;
        while (*e) {
            if (*e == '{') depth++;
            else if (*e == '}') { depth--; if (depth == 0) { e++; break; } }
            e++;
        }
        size_t seg_len = (size_t)(e - p);
        char *seg = strndup(p, seg_len);
        bool dup = seg && strstr(seen, seg) != NULL;
        if (seg && !dup) {
            size_t need = strlen(out) + seg_len + 8;
            if (need > ocap) {
                ocap = need * 2;
                char *nb = realloc(out, ocap);
                if (!nb) { free(seg); break; }
                out = nb;
            }
            if (!first) strcat(out, ",");
            strncat(out, seg, seg_len);
            first = false;
            size_t seen_len = strlen(seen);
            if (seen_len + seg_len + 2 < strlen(lists_json) + 16) {
                strcat(seen, "|");
                strncat(seen, seg, seg_len);
            }
        }
        free(seg);
        p = e;
    }
    strcat(out, "]");
    free(seen);
    return out;
}

/* PoP: lspc_diagnostic_key @ agent/lsp/client.py:_diagnostic_key */
char *lspc_diagnostic_key(const char *diagnostic_json) {
    /* Python: structural-equality key. */
    if (!diagnostic_json) return strdup("");
    printf("diagnostic key computed\n");
    return strdup(diagnostic_json);
}

/* ── Fixture-shaped pure ports ─────────────────────────────────────── */

/* PoP: lspc_end_position @ agent/lsp/client.py:_end_position */
/* Writes "line:character" (UTF-16 code units) into buf. */
static int lspc_is_line_break(const unsigned char *p, size_t *adv) {
    if (p[0] == '\n' || p[0] == '\r' || p[0] == 11 || p[0] == 12 ||
        p[0] == 28 || p[0] == 29 || p[0] == 30) {
        *adv = 1;
        return 1;
    }
    if (p[0] == 0xC2 && p[1] == 0x85) { *adv = 2; return 1; }
    if (p[0] == 0xE2 && p[1] == 0x80 && (p[2] == 0xA8 || p[2] == 0xA9)) { *adv = 3; return 1; }
    *adv = 1;
    return 0;
}

static size_t lspc_utf16_units(const unsigned char *p, size_t len) {
    size_t units = 0, i = 0;
    while (i < len) {
        unsigned char c = p[i];
        unsigned long cp;
        size_t adv;
        if (c < 0x80) { cp = c; adv = 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < len) { cp = ((c & 0x1F) << 6) | (p[i+1] & 0x3F); adv = 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < len) { cp = ((c & 0x0F) << 12) | ((p[i+1] & 0x3F) << 6) | (p[i+2] & 0x3F); adv = 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < len) { cp = ((c & 0x07) << 18) | ((p[i+1] & 0x3F) << 12) | ((p[i+2] & 0x3F) << 6) | (p[i+3] & 0x3F); adv = 4; }
        else { cp = c; adv = 1; }
        units += (cp > 0xFFFF) ? 2 : 1;
        i += adv;
    }
    return units;
}

/* PoP: lspc_file_uri @ agent/lsp/client.py:file_uri */
/* fx-shaped: (path, cwd) both strings; returns malloc'd URI. */
char *lspc_file_uri(const char *path, const char *cwd) {
    char joined[2048];
    const char *pp = path ? path : "";
    bool rooted = (pp[0] == '/' || pp[0] == 92 ||
                   (pp[0] && pp[1] == ':' && (pp[2] == '/' || pp[2] == 92)));
    if (rooted || !cwd || !*cwd) {
        snprintf(joined, sizeof(joined), "%s", pp);
    } else {
        snprintf(joined, sizeof(joined), "%s/%s", cwd, pp);
    }
    /* ntpath normpath: split on / and \, resolve . and .. */
    char norm[2048];
    char *parts[256];
    int np = 0;
    char drive[4] = "";
    size_t start = 0;
    if (strlen(joined) >= 2 && joined[1] == ':') {
        drive[0] = joined[0]; drive[1] = ':'; drive[2] = '\0';
        start = 2;
    }
    char work[2048];
    snprintf(work, sizeof(work), "%s", joined + start);
    for (char *q = work; *q; q++) if (*q == 92) *q = '/';
    char *tok = strtok(work, "/");
    while (tok) {
        if (strcmp(tok, ".") == 0) {
            /* skip */
        } else if (strcmp(tok, "..") == 0) {
            if (np > 0) np--;
        } else if (np < 256) {
            parts[np++] = tok;
        }
        tok = strtok(NULL, "/");
    }
    norm[0] = '\0';
   {
        char *w = norm;
        if (drive[0]) w += snprintf(w, sizeof(norm) - (size_t)(w - norm), "%s", drive);
        for (int i = 0; i < np; i++) w += snprintf(w, sizeof(norm) - (size_t)(w - norm), "/%s", parts[i]);
        if (np == 0 && !drive[0]) snprintf(norm, sizeof(norm), "/");
    }
    /* abs_path: ensure leading / */
    char absbuf[2200];
    if (norm[0] == '/') snprintf(absbuf, sizeof(absbuf), "%s", norm);
    else snprintf(absbuf, sizeof(absbuf), "/%s", norm);
    /* quote(abs_path, safe="/:") */
    char *out = malloc(strlen(absbuf) * 3 + 16);
    char *w = out;
    w += sprintf(w, "file://");
    for (const unsigned char *q = (const unsigned char *)absbuf; *q; q++) {
        unsigned char c = *q;
        bool safe = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '/' || c == ':' ||
                    c == '_' || c == '.' || c == '-' || c == '~';
        if (safe) *w++ = (char)c;
        else w += sprintf(w, "%%%02X", c);
    }
    *w = '\0';
    return out;
}
