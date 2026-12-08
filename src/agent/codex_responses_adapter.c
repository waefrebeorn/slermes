#include <math.h>
#include "json.h"
/*
 * codex_responses_adapter.c — Faithful C11 port of Python
 * agent/codex_responses_adapter.py. See codex_responses_adapter.h for the
 * 1:1 function-name mapping. Operates over json_node_t (libjson).
 */
#include "codex_responses_adapter.h"
#include "slermes_identity.h"
#include "hermes_json.h"
#include "hermes_crypto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifndef MAX
#define MAX(a,b) ((a)>(b)?(a):(b))
#endif

static void to_hex(const unsigned char *bin, size_t n, char *out) {
    static const char *hx = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) { out[i*2] = hx[bin[i] >> 4]; out[i*2+1] = hx[bin[i] & 0xF]; }
    out[n*2] = '\0';
}

/* ── _classify_responses_issuer ─────────────────────────────────────────── */
static char *cra_pf_trimdup(const char *s);

static void cra_normalize_route_url(const char *raw, char *out, size_t out_cap) {
    snprintf(out, out_cap, "%s", raw ? raw : "");
    if (!raw || !*raw) return;
    for (const char *p = raw; *p; p++) if ((unsigned char)*p <= 0x20) return;
    const char *scheme_end = strstr(raw, "://");
    if (!scheme_end || scheme_end == raw) return;
    size_t scheme_len = (size_t)(scheme_end - raw);
    if (scheme_len >= 32) return;
    char scheme[32];
    for (size_t i = 0; i < scheme_len; i++) scheme[i] = (char)tolower((unsigned char)raw[i]);
    scheme[scheme_len] = '\0';
    const char *auth = scheme_end + 3;
    const char *auth_end = auth;
    while (*auth_end && *auth_end != '/' && *auth_end != '?' && *auth_end != '#') auth_end++;
    if (auth_end == auth) return;
    const char *at = NULL;
    for (const char *p = auth; p < auth_end; p++) if (*p == '@') at = p;
    const char *hostport = at ? at + 1 : auth;
    if (hostport >= auth_end) return;
    char hostname[256];
    long port = -1;
    int bracketed = (*hostport == '[');
    const char *host_end = auth_end;
    if (bracketed) {
        const char *cb = memchr(hostport, ']', (size_t)(auth_end - hostport));
        if (!cb) return;
        size_t hl = (size_t)(cb - (hostport + 1));
        if (hl >= sizeof(hostname)) return;
        memcpy(hostname, hostport + 1, hl); hostname[hl] = '\0';
        host_end = cb + 1;
        if (host_end < auth_end) {
            if (*host_end != ':') return;
            host_end++;
            if (host_end < auth_end) {
                port = 0;
                for (const char *p = host_end; p < auth_end; p++) {
                    if (!isdigit((unsigned char)*p)) return;
                    port = port * 10 + (*p - '0');
                    if (port > 65535) return;
                }
            }
        }
    } else {
        const char *colon = NULL;
        for (const char *p = hostport; p < auth_end; p++) if (*p == ':') { colon = p; break; }
        const char *hend = colon ? colon : auth_end;
        size_t hl = (size_t)(hend - hostport);
        if (hl == 0 || hl >= sizeof(hostname)) return;
        memcpy(hostname, hostport, hl); hostname[hl] = '\0';
        if (colon && colon + 1 < auth_end) {
            port = 0;
            for (const char *p = colon + 1; p < auth_end; p++) {
                if (!isdigit((unsigned char)*p)) return;
                port = port * 10 + (*p - '0');
                if (port > 65535) return;
            }
        }
    }
    if (!*hostname) return;
    {
        char *pct = strchr(hostname, '%');
        size_t zone_at = pct ? (size_t)(pct - hostname) : strlen(hostname);
        for (size_t i = 0; i < zone_at; i++) hostname[i] = (char)tolower((unsigned char)hostname[i]);
    }
    int had_query = 0;
    {
        const char *hash = strchr(raw, '#');
        const char *lim = hash ? hash : raw + strlen(raw);
        for (const char *p = raw; p < lim; p++) if (*p == '?') { had_query = 1; break; }
    }
    const char *path_start = auth_end;
    const char *path_end = path_start;
    while (*path_end && *path_end != '?' && *path_end != '#') path_end++;
    size_t path_len = (size_t)(path_end - path_start);
    if (!had_query && path_len > 0 && path_start[path_len - 1] == '/') path_len--;
    const char *query = NULL;
    size_t query_len = 0;
    if (*path_end == '?') {
        query = path_end + 1;
        const char *qe = query;
        while (*qe && *qe != '#') qe++;
        query_len = (size_t)(qe - query);
    }
    int wrap_bracket = bracketed || strchr(hostname, ':') != NULL;
    int default_port = (port == 80 && strcmp(scheme, "http") == 0) ||
                       (port == 443 && strcmp(scheme, "https") == 0);
    char hostbuf[320];
    if (at) {
        size_t ulen = (size_t)(at - auth);
        if (wrap_bracket) snprintf(hostbuf, sizeof(hostbuf), "%.*s@[%s]", (int)ulen, auth, hostname);
        else snprintf(hostbuf, sizeof(hostbuf), "%.*s@%s", (int)ulen, auth, hostname);
    } else {
        if (wrap_bracket) snprintf(hostbuf, sizeof(hostbuf), "[%s]", hostname);
        else snprintf(hostbuf, sizeof(hostbuf), "%s", hostname);
    }
    if (port >= 0 && !default_port) {
        size_t used = strlen(hostbuf);
        snprintf(hostbuf + used, sizeof(hostbuf) - used, ":%ld", port);
    }
    char *dst = out;
    size_t cap = out_cap;
    int n1 = snprintf(dst, cap, "%s://%s%.*s", scheme, hostbuf, (int)path_len, path_start);
    if (n1 < 0) return;
    dst += n1 < (int)cap ? n1 : (int)cap - 1;
    cap -= (size_t)(dst - out);
    if (query_len > 0) {
        int n2 = snprintf(dst, cap, "?%.*s", (int)query_len, query);
        if (n2 > 0) dst += n2 < (int)cap ? n2 : (int)cap - 1;
    } else if (had_query) {
        int n2 = snprintf(dst, cap, "?");
        if (n2 > 0) dst += n2;
    }
    *dst = '\0';
}

const char *classify_responses_issuer(int is_xai_responses, const char *endpoint_kind,
                                            int is_codex_backend,
                                            const char *base_url) {
    if (is_xai_responses) return "xai_responses";
    if (endpoint_kind && *endpoint_kind) return endpoint_kind;
    if (is_codex_backend) return "codex_backend";
    if (!base_url || !*base_url) return "other";
    static char buf[2048];
    char *trimmed = cra_pf_trimdup(base_url);
    static char norm[2048];
    cra_normalize_route_url(trimmed, norm, sizeof(norm));
    free(trimmed);
    snprintf(buf, sizeof(buf), "other:%s", norm);
    return buf;
}

/* ── Harmony token neutralization (port of _neutralize_harmony_tokens) ───── */
/* Fullwidth pipe U+FF5C used to defang the reserved <||> control tokens. */
static const char *HARMONY_CTRL_RE = "<\\|(start|end|channel|message|constrain|return|call)\\|>";
/* Minimal regex: matched by hand below (only 7 fixed alternations). */
static int match_harmony_token(const char *s, size_t len, size_t *end) {
    /* s must start with "<|" ; check the 7 channel words + trailing "|>". */
    static const char *words[] = {"start","end","channel","message","constrain","return","call"};
    if (len < 5 || s[0] != '<' || s[1] != '|') return 0;
    for (size_t i = 0; i < 7; i++) {
        size_t wlen = strlen(words[i]);
        if (len >= 3 + wlen + 1 && strncmp(s + 2, words[i], wlen) == 0 &&
            s[2 + wlen] == '|' && s[3 + wlen] == '>') {
            *end = 3 + wlen + 1;
            return 1;
        }
    }
    return 0;
}
static int has_cf(const char *text) {
    /* Unicode format-control category (Cf). Approximate: scan for C1/Cf
     * range U+200B (zero-width space) and a few common Cf chars. */
    for (const unsigned char *p = (const unsigned char *)text; *p; ) {
        if (*p < 0x80) { p++; continue; }
        /* UTF-8 decode first byte */
        unsigned int cp; size_t n;
        if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1F; n = 1; }
        else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0F; n = 2; }
        else if ((*p & 0xF8) == 0xF0) { cp = *p & 0x07; n = 3; }
        else { p++; continue; }
        for (size_t k = 0; k < n && p[k+1]; k++) cp = (cp << 6) | (p[k+1] & 0x3F);
        p += n + 1;
        /* Cf range checks (simplified subset): U+200B,U+200C,U+200D,U+200E,
         * U+2028,U+2029,U+FEFF,U+2060..U+206F */
        if (cp == 0x200B || cp == 0x200C || cp == 0x200D || cp == 0x200E ||
            cp == 0x2028 || cp == 0x2029 || cp == 0xFEFF ||
            (cp >= 0x2060 && cp <= 0x206F)) return 1;
    }
    return 0;
}

/* Decode one UTF-8 codepoint at *p; advance *p past it. Returns codepoint. */
static unsigned int utf8_next(const char **p) {
    const unsigned char *s = (const unsigned char *)*p;
    unsigned int cp; size_t n;
    if ((*s & 0x80) == 0) { cp = *s; *p = (const char *)(s + 1); return cp; }
    if ((*s & 0xE0) == 0xC0) { cp = *s & 0x1F; n = 1; }
    else if ((*s & 0xF0) == 0xE0) { cp = *s & 0x0F; n = 2; }
    else if ((*s & 0xF8) == 0xF0) { cp = *s & 0x07; n = 3; }
    else { *p = (const char *)(s + 1); return 0xFFFD; }
    for (size_t k = 0; k < n; k++) cp = (cp << 6) | (s[k + 1] & 0x3F);
    *p = (const char *)(s + n + 1);
    return cp;
}

/* Returns 1 if codepoint is Unicode format-control (Cf). */
static int is_cf(unsigned int cp) {
    return cp == 0x200B || cp == 0x200C || cp == 0x200D || cp == 0x200E ||
           cp == 0x2028 || cp == 0x2029 || cp == 0xFEFF ||
           (cp >= 0x2060 && cp <= 0x206F);
}

char *neutralize_harmony_tokens(const char *text) {
    if (!text) return strdup("");
    /* Pass 1: drop all Cf codepoints (faithful to Python's
     * "".join(ch for ch in text if unicodedata.category(ch) != "Cf")). */
    size_t srclen = strlen(text);
    char *clean = malloc(srclen + 1);
    size_t o = 0;
    const char *p = text;
    while (*p) {
        const char *mark = p;
        unsigned int cp = utf8_next(&p);
        if (is_cf(cp)) continue;            /* strip format-control */
        for (const char *q = mark; q < p; q++) clean[o++] = *q;
    }
    clean[o] = '\0';

    /* Pass 2: defang Harmony control tokens <|word|> -> <｜word｜> (fullwidth
     * pipes U+FF5C). Mirrors HARMONY_CTRL_RE.sub(lambda m: f"<｜{m.group(1)}｜>"). */
    size_t clen = o;
    size_t cap = clen * 3 + 16;
    char *out = malloc(cap);
    if (!out) { free(clean); return NULL; }
    size_t w = 0;
    for (size_t i = 0; i < clen; ) {
        size_t end;
        if (match_harmony_token(clean + i, clen - i, &end)) {
            out[w++] = '<';
            out[w++] = (char)0xEF; out[w++] = (char)0xBD; out[w++] = (char)0x9C; /* ｜ */
            for (size_t k = 2; k < end - 2; k++) out[w++] = clean[i + k];
            out[w++] = (char)0xEF; out[w++] = (char)0xBD; out[w++] = (char)0x9C;
            out[w++] = '>';
            i += end;
        } else {
            out[w++] = clean[i++];
        }
    }
    out[w] = '\0';
    free(clean);
    return out;
}

/* ── _neutralize_harmony_structure ──────────────────────────────────────── */
json_node_t *neutralize_harmony_structure(const json_node_t *value) {
    if (!value) return NULL;
    if (value->type == JSON_STRING) {
        char *n = neutralize_harmony_tokens(json_string_value(value));
        json_node_t *r = json_new_string(n ? n : "");
        free(n);
        return r;
    }
    if (value->type == JSON_ARRAY) {
        json_node_t *arr = json_new_array();
        size_t n = json_array_count(value);
        for (size_t i = 0; i < n; i++) {
            json_node_t *it = json_get(value, i);
            json_node_t *nn = neutralize_harmony_structure(it);
            if (!nn) { json_free(arr); return NULL; }
            json_array_append(arr, nn);
        }
        return arr;
    }
    if (value->type == JSON_OBJECT) {
        json_node_t *obj = json_new_object();
        for (size_t i = 0; i < value->c.count; i++) {
            const char *key = value->c.keys[i];
            char *nk = neutralize_harmony_tokens(key);
            if (nk && strcmp(nk, key) != 0) { free(nk); json_free(obj); return NULL; }
            free(nk);
            json_node_t *nn = neutralize_harmony_structure(value->c.items[i]);
            if (!nn) { json_free(obj); return NULL; }
            json_object_set(obj, key, nn);
        }
        return obj;
    }
    return json_copy(value);
}

/* ── _chat_content_to_responses_parts ───────────────────────────────────── */
static void cra_normalize_ptype(const char *raw, char *buf, size_t cap) {
    size_t w = 0;
    if (!raw) raw = "";
    while (*raw && isspace((unsigned char)*raw)) raw++;
    for (; *raw; raw++) {
        unsigned char c = (unsigned char)*raw;
        if (isspace(c)) break;
        if (w + 1 < cap) buf[w++] = (char)tolower(c);
    }
    buf[w] = '\0';
}

json_node_t *chat_content_to_responses_parts(const json_node_t *content,
                                                   const char *role) {
    const char *text_type = (role && strcmp(role, "assistant") == 0) ? "output_text" : "input_text";
    if (!content || content->type != JSON_ARRAY) return json_new_array();
    size_t n = json_array_count(content);
    for (size_t i = 0; i < n; i++) {
        json_node_t *part = json_get(content, i);
        if (!part || part->type != JSON_OBJECT) continue;
        char pt[64];
        cra_normalize_ptype(json_get_str(part, "type", ""), pt, sizeof(pt));
        if (strcmp(pt, "video")==0 || strcmp(pt, "video_url")==0 || strcmp(pt, "input_video")==0)
            return NULL;
    }
    json_node_t *out = json_new_array();
    for (size_t i = 0; i < n; i++) {
        json_node_t *part = json_get(content, i);
        if (!part) continue;
        if (part->type == JSON_STRING) {
            const char *s = json_string_value(part);
            if (s && *s) {
                json_node_t *o = json_new_object();
                json_object_set(o, "type", json_new_string(text_type));
                json_object_set(o, "text", json_new_string(s));
                json_array_append(out, o);
            }
            continue;
        }
        if (part->type != JSON_OBJECT) continue;
        char ptype[64];
        cra_normalize_ptype(json_get_str(part, "type", ""), ptype, sizeof(ptype));
        if (strcmp(ptype, "text") == 0 || strcmp(ptype, "input_text") == 0 ||
            strcmp(ptype, "output_text") == 0) {
            const char *t = json_get_str(part, "text", "");
            if (t && *t) {
                json_node_t *o = json_new_object();
                json_object_set(o, "type", json_new_string(text_type));
                json_object_set(o, "text", json_new_string(t));
                json_array_append(out, o);
            }
            continue;
        }
        if (strcmp(ptype, "image_url") == 0 || strcmp(ptype, "input_image") == 0) {
            if (role && strcmp(role, "assistant") == 0) {
                json_node_t *o = json_new_object();
                json_object_set(o, "type", json_new_string("output_text"));
                json_object_set(o, "text", json_new_string("[Assistant image omitted during replay]"));
                json_array_append(out, o);
                continue;
            }
            json_node_t *iref = json_object_get(part, "image_url");
            const char *url = NULL, *detail = NULL;
            if (iref && iref->type == JSON_OBJECT) {
                url = json_get_str(iref, "url", NULL);
                detail = json_get_str(iref, "detail", NULL);
            } else if (iref && iref->type == JSON_STRING) {
                url = json_string_value(iref);
            } else {
                url = json_get_str(part, "image_url", NULL);
            }
            detail = json_get_str(part, "detail", detail);
            if (url && *url) {
                char header[128];
                size_t hl = 0;
                const char *comma = strchr(url, ',');
                size_t limit = comma ? (size_t)(comma - url) : strlen(url);
                if (limit >= sizeof(header)) limit = sizeof(header) - 1;
                for (; hl < limit; hl++) header[hl] = (char)tolower((unsigned char)url[hl]);
                header[hl] = '\0';
                const char *unsupported = NULL;
                char media[80];
                if (strncmp(header, "data:image/", 11) == 0) {
                    char subtype[48];
                    const char *st = header + 11;
                    const char *semi = strchr(st, ';');
                    size_t sl = semi ? (size_t)(semi - st) : strlen(st);
                    while (sl > 0 && isspace((unsigned char)st[sl-1])) sl--;
                    while (*st && isspace((unsigned char)*st)) { st++; if (sl) sl--; }
                    if (sl == 0 || sl >= sizeof(subtype)) { unsupported = "image/unknown"; }
                    else {
                        memcpy(subtype, st, sl); subtype[sl] = '\0';
                        if (strcmp(subtype, "jpg") == 0) snprintf(media, sizeof(media), "image/jpeg");
                        else snprintf(media, sizeof(media), "image/%s", subtype);
                        if (strcmp(media, "image/jpeg")!=0 && strcmp(media, "image/png")!=0 &&
                            strcmp(media, "image/gif")!=0 && strcmp(media, "image/webp")!=0)
                            unsupported = media;
                    }
                    if (unsupported && unsupported == media) { /* points into media buffer */ }
                    else if (unsupported) { strncpy(media, unsupported, sizeof(media)-1); media[sizeof(media)-1]='\0'; unsupported = media; }
                }
                if (unsupported) {
                    char msg[160];
                    snprintf(msg, sizeof(msg), "[image omitted: %s is not a supported image format]", unsupported);
                    json_node_t *o = json_new_object();
                    json_object_set(o, "type", json_new_string("input_text"));
                    json_object_set(o, "text", json_new_string(msg));
                    json_array_append(out, o);
                } else {
                    json_node_t *o = json_new_object();
                    json_object_set(o, "type", json_new_string("input_image"));
                    json_object_set(o, "image_url", json_new_string(url));
                    if (detail) {
                        while (*detail && isspace((unsigned char)*detail)) detail++;
                        size_t dl = strlen(detail);
                        while (dl > 0 && isspace((unsigned char)detail[dl-1])) dl--;
                        if (dl) {
                            char *dt = strndup(detail, dl);
                            if (dt) { json_object_set(o, "detail", json_new_string(dt)); free(dt); }
                        }
                    }
                    json_array_append(out, o);
                }
            }
        }
    }
    return out;
}

/* ── _summarize_user_message_for_log ───────────────────────────────────── */
char *summarize_user_message_for_log(const json_node_t *content,
                                           const char *sep) {
    if (!content) return strdup("");
    if (content->type == JSON_STRING) return strdup(json_string_value(content));
    if (content->type != JSON_ARRAY) {
        char tmp[64]; snprintf(tmp, sizeof(tmp), "%p", (void *)content);
        return strdup(tmp);
    }
    if (!sep) sep = " ";     /* python's separator parameter has a default; NULL here crashed on strlen */
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    buf[0] = '\0';
    size_t n = json_array_count(content);
    int image_count = 0;
    for (size_t i = 0; i < n; i++) {
        json_node_t *part = json_get(content, i);
        if (!part) continue;
        if (part->type == JSON_STRING) {
            const char *s = json_string_value(part);
            if (s && *s) {
                size_t need = len + strlen(s) + (len ? strlen(sep) : 0) + 1;
                if (need > cap) {
                    size_t nc = need * 2;
                    char *g = realloc(buf, nc);
                    if (!g) { free(buf); return NULL; }
                    buf = g; cap = nc;
                }
                if (len) { strcat(buf, sep); len += strlen(sep); }
                strcat(buf, s); len += strlen(s);
            }
            continue;
        }
        if (part->type != JSON_OBJECT) continue;
        const char *ptype = json_get_str(part, "type", "");
        if (strcmp(ptype, "text") == 0 || strcmp(ptype, "input_text") == 0 ||
            strcmp(ptype, "output_text") == 0) {
            const char *t = json_get_str(part, "text", "");
            if (t && *t) {
                size_t need = len + strlen(t) + (len ? strlen(sep) : 0) + 1;
                if (need > cap) {
                    size_t nc = need * 2;
                    char *g = realloc(buf, nc);
                    if (!g) { free(buf); return NULL; }
                    buf = g; cap = nc;
                }
                if (len) { strcat(buf, sep); len += strlen(sep); }
                strcat(buf, t); len += strlen(t);
            }
        } else if (strcmp(ptype, "image_url") == 0 || strcmp(ptype, "input_image") == 0) {
            image_count++;
        }
    }
    /* trim trailing whitespace */
    while (len > 0 && isspace((unsigned char)buf[len - 1])) buf[--len] = '\0';
    if (image_count) {
        char note[32];
        snprintf(note, sizeof(note), "[%d image%s]", image_count, image_count == 1 ? "" : "s");
        size_t need = len + strlen(note) + 2;
        if (need > cap) {
            char *g = realloc(buf, need);
            if (!g) { free(buf); return NULL; }
            buf = g; cap = need;
        }
        if (len) { strcat(buf, " "); }
        strcat(buf, note);
    }
    return buf;
}

/* ── _deterministic_call_id ────────────────────────────────────────────── */
/* delegates to agent/message_sanitization.deterministic_call_id (C port) */
char *deterministic_call_id(const char *fn_name, const char *arguments,
                                  int index) {
    /* LIVE Python (agent/message_sanitization.py):
     *     seed = f"{fn_name}:{arguments}:{index}"
     *     return f"call_{hashlib.sha256(seed.encode()).hexdigest()[:12]}"
     *
     * The previous body was a second, WRONG implementation under the same name: MD5 instead of SHA256,
     * 0x1F field separators instead of colons, the whole 32-char digest instead of the first 12, and a
     * fixed 4096-byte seed that silently truncated long arguments. It produced a different id for every
     * possible input, so nothing that derives a cache key from a deterministic call id could ever match
     * Python. (A correct port already lives in src/agent/message_sanitization.c; this one was never
     * reconciled with it.) */
    const char *fn = fn_name ? fn_name : "";
    const char *ar = arguments ? arguments : "";
    size_t need = strlen(fn) + strlen(ar) + 40;
    char *seed = malloc(need);
    if (!seed) return NULL;
    snprintf(seed, need, "%s:%s:%d", fn, ar, index);
    unsigned char digest[CRYPTO_SHA256_LEN];
    crypto_sha256((const unsigned char *)seed, strlen(seed), digest);
    free(seed);
    char hex[CRYPTO_SHA256_LEN * 2 + 1];
    to_hex(digest, CRYPTO_SHA256_LEN, hex);
    char *out = malloc(6 + 12 + 1);
    if (!out) return NULL;
    snprintf(out, 6 + 12 + 1, "call_%.12s", hex);
    return out;
}

/* ── _clamp_responses_call_id ──────────────────────────────────────────── */
char *clamp_responses_call_id(const char *call_id) {
    if (!call_id) return strdup("");
    size_t L = strlen(call_id);
    if (L <= MAX_RESPONSES_ITEM_ID_LENGTH) return strdup(call_id);
    unsigned char digest[CRYPTO_SHA256_LEN];
    crypto_sha256((const unsigned char *)call_id, L, digest);
    char hex[CRYPTO_SHA256_LEN * 2 + 1];
    to_hex(digest, CRYPTO_SHA256_LEN, hex);
    /* LIVE Python: f"call_{sha256(call_id).hexdigest()[:32]}" -- 37 characters. The C emitted
     * "call_" + the WHOLE 64-char digest into a 64-byte buffer, so snprintf truncated it to 63: a
     * different id for every clamped call. The docstring's whole point is that the surrogate is a pure
     * function of the original so a function_call and its function_call_output agree -- they cannot agree
     * with Python while the derivation differs. */
    char *out = malloc(5 + 32 + 1);
    if (!out) return NULL;
    snprintf(out, 5 + 32 + 1, "call_%.32s", hex);
    return out;
}

/* ── _split_responses_tool_id ──────────────────────────────────────────── */
void split_responses_tool_id(const char *raw_id, char **out_call_id,
                                   char **out_response_item_id) {
    *out_call_id = NULL; *out_response_item_id = NULL;
    if (!raw_id || !*raw_id) return;
    char *v = strdup(raw_id);
    if (!v) return;
    /* strip */
    char *p = v; while (*p && isspace((unsigned char)*p)) p++;
    size_t sl = strlen(p); while (sl && isspace((unsigned char)p[sl-1])) p[--sl] = '\0';
    if (!*p) { free(v); return; }
    char *bar = strchr(p, '|');
    if (bar) {
        *bar = '\0';
        char *cid = p, *rid = bar + 1;
        /* trim */
        char *c = cid; while (*c && isspace((unsigned char)*c)) c++;
        char *e = cid + strlen(cid); while (e > c && isspace((unsigned char)e[-1])) *--e = '\0';
        char *r = rid; while (*r && isspace((unsigned char)*r)) r++;
        char *re = rid + strlen(rid); while (re > r && isspace((unsigned char)*re)) *--re = '\0';
        *out_call_id = *c ? strdup(c) : NULL;
        *out_response_item_id = *r ? strdup(r) : NULL;
        free(v);
        return;
    }
    if (strncmp(p, "fc_", 3) == 0) {
        *out_response_item_id = strdup(p);
    } else {
        *out_call_id = strdup(p);
    }
    free(v);
}

/* ── _derive_responses_function_call_id ─────────────────────────────────── */
char *derive_responses_function_call_id(const char *call_id,
                                             const char *response_item_id) {
    /* python: response_item_id.strip().startswith("fc_") -> returns the STRIPPED id. */
    if (response_item_id) {
        const char *a = response_item_id;
        while (*a && isspace((unsigned char)*a)) a++;
        size_t n2 = strlen(a);                       /* length AFTER the left trim */
        while (n2 > 0 && isspace((unsigned char)a[n2-1])) n2--;
        if (n2 >= 3 && strncmp(a, "fc_", 3) == 0) {
            char *r = malloc(n2 + 1); if (!r) return NULL; memcpy(r, a, n2); r[n2] = 0; return r;
        }
    }
    char src[2048];
    snprintf(src, sizeof(src), "%s", call_id ? call_id : "");
    /* trim */
    char *s = src; while (*s && isspace((unsigned char)*s)) s++;
    size_t sl = strlen(s); while (sl && isspace((unsigned char)s[sl-1])) s[--sl] = '\0';
    if (strncmp(s, "fc_", 3) == 0) return strdup(s);
    if (strncmp(s, "call_", 5) == 0 && strlen(s) > 5) {
        char *out = malloc(strlen(s) + 1);
        if (!out) return NULL;
        snprintf(out, strlen(s) + 1, "fc_%s", s + 5);
        return out;
    }
    /* sanitize: keep [A-Za-z0-9_-] */
    char san[2048]; size_t j = 0;
    for (size_t i = 0; s[i] && j < sizeof(san) - 1; i++)
        if (isalnum((unsigned char)s[i]) || s[i] == '_' || s[i] == '-') san[j++] = s[i];
    san[j] = '\0';
    if (strncmp(san, "fc_", 3) == 0) return strdup(san);
    if (strncmp(san, "call_", 5) == 0 && strlen(san) > 5) {
        char *out = malloc(strlen(san) + 1);
        if (!out) return NULL;
        snprintf(out, strlen(san) + 1, "fc_%s", san + 5);
        return out;
    }
    if (*san) {
        /* "fc_" + up to 48 chars needs strlen(san)-capped + 4 bytes: the old +3
         * under-allocated by one and truncated every id ("abc" -> "fc_ab"). */
        size_t keep = strlen(san) > 48 ? 48 : strlen(san);
        char *out = malloc(keep + 4);
        if (!out) return NULL;
        snprintf(out, keep + 4, "fc_%.48s", san);
        return out;
    }
    /* python hashes this fallback with sha1 (have_sha1), NOT sha256.
     * seed = source or str(response_item_id or "") or uuid4().hex -- source is the
     * TRIMMED call_id, so an all-whitespace/empty one falls through to the item id. */
    const char *seed = s[0] ? s : (response_item_id ? response_item_id : "");
    unsigned char raw[CRYPTO_SHA1_LEN];
    crypto_sha1((const unsigned char *)seed, strlen(seed), raw);
    char hex[CRYPTO_SHA1_LEN * 2 + 1];
    to_hex(raw, CRYPTO_SHA1_LEN, hex);
    char *out = malloc(64);
    if (!out) return NULL;
    snprintf(out, 64, "fc_%.24s", hex);
    return out;
}

/* ── _responses_tools ───────────────────────────────────────────────────── */
json_node_t *responses_tools(const json_node_t *tools) {
    if (!tools || tools->type != JSON_ARRAY) return NULL;
    json_node_t *out = json_new_array();
    size_t n = json_array_count(tools);
    for (size_t i = 0; i < n; i++) {
        json_node_t *item = json_get(tools, i);
        if (!item || item->type != JSON_OBJECT) continue;
        json_node_t *fn = json_object_get(item, "function");
        if (!fn || fn->type != JSON_OBJECT) continue;
        const char *name = json_get_str(fn, "name", "");
        if (!name) continue;
        const char *np = name;
        while (*np && isspace((unsigned char)*np)) np++;
        if (!*np) continue;
        json_node_t *o = json_new_object();
        json_object_set(o, "type", json_new_string("function"));
        json_object_set(o, "name", json_new_string(name));
        const char *desc = json_get_str(fn, "description", "");
        json_object_set(o, "description", json_new_string(desc ? desc : ""));
        json_object_set(o, "strict", json_new_bool(json_get_bool(fn, "strict", false) ? 1 : 0));
        json_node_t *params = json_object_get(fn, "parameters");
        if (!params) {
            json_node_t *empty = json_new_object();
            json_object_set(empty, "type", json_new_string("object"));
            json_node_t *props = json_new_object();
            json_object_set(empty, "properties", props);
            params = empty;
        }
        json_object_set(o, "parameters", json_copy(params));
        json_array_append(out, o);
    }
    /* return NULL if empty (mirrors Python `converted or None`) */
    if (json_array_count(out) == 0) { json_free(out); return NULL; }
    return out;
}

/* ── _normalize_responses_message_status ───────────────────────────────── */
char *normalize_responses_message_status(const json_node_t *value,
                                               const char *default_status) {
    static const char *statuses[] = {"completed","incomplete","in_progress"};
    const char *def = default_status ? default_status : "completed";
    if (value && value->type == JSON_STRING) {
        /* LIVE Python: value.strip().lower().replace("-","_").replace(" ","_"), then membership in
         * _RESPONSE_MESSAGE_STATUSES else default. The strip happens BEFORE the space->underscore
         * replacement, so " completed " is "completed"; the old body replaced the edge spaces too and
         * produced "_completed_", which is not a member -- so with any non-default `default` it answered
         * the default instead of the real status. json_string_value can also be NULL. */
        const char *s = json_string_value(value);
        if (!s) s = "";
        while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
        size_t sl = strlen(s);
        while (sl && (s[sl-1] == ' ' || s[sl-1] == '\t' || s[sl-1] == '\n' || s[sl-1] == '\r')) sl--;
        char buf[64];
        size_t i = 0;
        for (size_t k = 0; k < sl && i < sizeof(buf) - 1; k++) {
            char c = s[k];
            if (c == '-' || c == ' ') c = '_';
            else if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
            buf[i++] = c;
        }
        buf[i] = '\0';
        for (int k = 0; k < 3; k++) if (strcmp(buf, statuses[k]) == 0) return strdup(buf);
    }
    return strdup(def);
}

/* ── _extract_responses_message_text ───────────────────────────────────── */
char *extract_responses_message_text(const json_node_t *item) {
    if (!item || item->type != JSON_OBJECT) return strdup("");
    json_node_t *content = json_object_get(item, "content");
    if (!content || content->type != JSON_ARRAY) return strdup("");
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    buf[0] = '\0';
    size_t n = json_array_count(content);
    for (size_t i = 0; i < n; i++) {
        json_node_t *part = json_get(content, i);
        if (!part || part->type != JSON_OBJECT) continue;
        const char *pt = json_get_str(part, "type", "");
        if (strcmp(pt, "output_text") != 0 && strcmp(pt, "text") != 0) continue;
        const char *t = json_get_str(part, "text", "");
        if (t && *t) {
            size_t need = len + strlen(t) + 2;
            if (need > cap) {
                size_t nc = need * 2;
                char *g = realloc(buf, nc);
                if (!g) { free(buf); return NULL; }
                buf = g; cap = nc;
            }
            strcat(buf, t); len += strlen(t);
        }
    }
    while (len > 0 && isspace((unsigned char)buf[len - 1])) buf[--len] = '\0';
    buf[len] = '\0';
    return buf;
}

/* ── _extract_responses_reasoning_text ─────────────────────────────────── */
char *extract_responses_reasoning_text(const json_node_t *item) {
    if (!item || item->type != JSON_OBJECT) return strdup("");
    json_node_t *summary = json_object_get(item, "summary");
    if (summary && summary->type == JSON_ARRAY) {
        size_t cap = 4096, len = 0; char *buf = malloc(cap);
        if (!buf) return NULL;
        buf[0] = '\0';
        int any = 0;
        size_t n = json_array_count(summary);
        for (size_t i = 0; i < n; i++) {
            json_node_t *part = json_get(summary, i);
            if (!part || part->type != JSON_OBJECT) continue;
            const char *t = json_get_str(part, "text", "");
            if (t && *t) {
                any = 1;
                size_t need = len + strlen(t) + 2;
                if (need > cap) {
                    size_t nc = need * 2;
                    char *g = realloc(buf, nc);
                    if (!g) { free(buf); return NULL; }
                    buf = g; cap = nc;
                }
                if (len) { strcat(buf, "\n"); len += 1; }
                strcat(buf, t); len += strlen(t);
            }
        }
        if (any) {
            while (len > 0 && isspace((unsigned char)buf[len - 1])) buf[--len] = '\0';
            size_t start = 0;
            while (start < len && isspace((unsigned char)buf[start])) start++;
            if (start) memmove(buf, buf + start, len - start + 1);
            return buf;
        }
        free(buf);
    }
    const char *t = json_get_str(item, "text", "");
    if (!t) return strdup("");
    while (*t && isspace((unsigned char)*t)) t++;
    char *out = strdup(t);
    if (!out) return strdup("");
    size_t len = strlen(out);
    while (len > 0 && isspace((unsigned char)out[len - 1])) out[--len] = '\0';
    return out;
}

/* ── _format_responses_error ───────────────────────────────────────────── */
char *format_responses_error(const json_node_t *error_obj,
                                   const char *response_status) {
    const char *code = NULL, *message = NULL;
    if (error_obj && error_obj->type == JSON_OBJECT) {
        code = json_get_str(error_obj, "code", NULL);
        message = json_get_str(error_obj, "message", NULL);
    } else if (error_obj) {
        /* attribute-style: not available in C json_node_t; treat as raw */
        code = json_get_str(error_obj, "code", NULL);
        message = json_get_str(error_obj, "message", NULL);
    }
    char cb[256], mb[1024];
    cb[0] = mb[0] = '\0';
    if (code) { snprintf(cb, sizeof(cb), "%s", code); }
    if (message) { snprintf(mb, sizeof(mb), "%s", message); }
    if (*cb && *mb) {
        size_t on = strlen(cb) + strlen(mb) + 4;
        char *o = malloc(on);
        if (!o) return NULL;
        snprintf(o, on, "%s: %s", cb, mb);
        return o;
    }
    if (*mb) return strdup(mb);
    if (*cb) return strdup(cb);
    if (error_obj) { char *o = malloc(256); if (!o) return NULL; snprintf(o, 256, "%s", "<error-object>"); return o; }
    char *o = malloc(96);
    if (!o) return NULL;
    snprintf(o, 96, "Responses API returned status '%s'",
             response_status ? response_status : "");
    return o;
}

/* ── built-in tool types accepted on Responses `tools` ──────────────────── */
static int is_builtin_tool_type(const char *t) {
    static const char *bt[] = {"web_search","web_search_preview","file_search",
        "code_interpreter","image_generation","computer_use_preview","local_shell"};
    for (int i = 0; i < 7; i++) if (strcmp(t, bt[i]) == 0) return 1;
    return 0;
}

/* ── _chat_messages_to_responses_input ─────────────────────────────────── */
static char *cra_pf_trimdup(const char *s);
static int cra_pf_nonblank(const char *s);
static char *cra_pf_pystr(const json_node_t *v);
static char *cra_pf_coerce_tool_name(const char *name);
static int cra_pf_truthy(const json_node_t *v);
static void cra_hostname_of(const char *url, char *out, size_t cap);

typedef struct { char *base; int seen; char **queue; size_t qlen, qcap, qhead; } cra_cm_wire_entry;
typedef struct { cra_cm_wire_entry *v; size_t n, cap; } cra_cm_wire_state;

static cra_cm_wire_entry *cra_cm_wire_find(cra_cm_wire_state *st, const char *base, int create) {
    for (size_t i = 0; i < st->n; i++) if (strcmp(st->v[i].base, base) == 0) return &st->v[i];
    if (!create) return NULL;
    if (st->n == st->cap) {
        size_t nc = st->cap ? st->cap * 2 : 8;
        cra_cm_wire_entry *nv = realloc(st->v, nc * sizeof(cra_cm_wire_entry));
        if (!nv) return NULL;
        st->v = nv; st->cap = nc;
    }
    cra_cm_wire_entry *e = &st->v[st->n++];
    memset(e, 0, sizeof(*e));
    e->base = strdup(base);
    return e;
}

static char *cra_cm_wire_for_call(cra_cm_wire_state *st, const char *call_id) {
    char *base = clamp_responses_call_id(call_id ? call_id : "");
    cra_cm_wire_entry *e = cra_cm_wire_find(st, base, 1);
    if (!e) return base;
    int cnt = e->seen++;
    char *wire;
    if (cnt == 0) wire = strdup(base);
    else {
        char suffix[32];
        snprintf(suffix, sizeof(suffix), "_dup%d", cnt);
        char *tmp = malloc(strlen(base) + strlen(suffix) + 1);
        if (!tmp) { free(base); return strdup(""); }
        strcpy(tmp, base); strcat(tmp, suffix);
        wire = clamp_responses_call_id(tmp);
        free(tmp);
    }
    free(base);
    if (e->qlen == e->qcap) {
        size_t nc = e->qcap ? e->qcap * 2 : 4;
        char **nq = realloc(e->queue, nc * sizeof(char *));
        if (!nq) { free(wire); return strdup(""); }
        e->queue = nq; e->qcap = nc;
    }
    e->queue[e->qlen++] = strdup(wire);
    return wire;
}

static char *cra_cm_wire_for_output(cra_cm_wire_state *st, const char *call_id) {
    char *base = clamp_responses_call_id(call_id ? call_id : "");
    cra_cm_wire_entry *e = cra_cm_wire_find(st, base, 0);
    if (e && e->qhead < e->qlen) {
        char *w = e->queue[e->qhead++];
        char *dup = strdup(w);
        free(base);
        return dup;
    }
    return base;
}

static void cra_cm_wire_free(cra_cm_wire_state *st) {
    for (size_t i = 0; i < st->n; i++) {
        free(st->v[i].base);
        for (size_t q = 0; q < st->v[i].qlen; q++) free(st->v[i].queue[q]);
        free(st->v[i].queue);
    }
    free(st->v);
}

static int cra_cm_family_of(const char *model, char *buf, size_t cap) {
    static const char *fams[] = {"gpt-5.4", "gpt-5.5", "gpt-5.6", "gpt-6", NULL};
    if (!model) return 0;
    char *tmp = cra_pf_trimdup(model);
    for (char *p = tmp; *p; p++) *p = (char)tolower((unsigned char)*p);
    int found = 0;
    for (int i = 0; fams[i] && !found; i++) {
        size_t fl = strlen(fams[i]);
        if (strcmp(tmp, fams[i]) == 0 || strncmp(tmp, fams[i], fl) == 0) {
            char c = tmp[fl];
            if (c == '\0' || c == '-' || c == '.') { snprintf(buf, cap, "%s", fams[i]); found = 1; }
        }
    }
    free(tmp);
    return found;
}

static int cra_cm_model_can_read(const char *issuer_kind, const char *item_model, const char *current_model) {
    if (!current_model || !item_model || strcmp(item_model, current_model) == 0) return 1;
    char fc[32], fi[32];
    if (!cra_cm_family_of(current_model, fc, sizeof(fc))) return 0;
    if (!cra_cm_family_of(item_model, fi, sizeof(fi))) return 0;
    if (strcmp(fc, fi) != 0) return 0;
    if (!issuer_kind || strncmp(issuer_kind, "other:", 6) != 0) return 0;
    char host[256];
    cra_hostname_of(issuer_kind + 6, host, sizeof(host));
    return strcmp(host, "api.openai.com") == 0;
}

static char *cra_cm_canonical_issuer(const char *kind) {
    if (!kind) return NULL;
    if (strncmp(kind, "other:", 6) == 0) {
        const char *r = classify_responses_issuer(0, NULL, 0, kind + 6);
        return strdup(r ? r : "");
    }
    return strdup(kind);
}

static char *cra_cm_coerce_arguments(const json_node_t *a) {
    char *raw = NULL;
    if (!a) raw = strdup("{}");
    else if (a->type == JSON_OBJECT) raw = json_dumps_default(a);
    else if (a->type == JSON_STRING) { const char *s = json_string_value(a); raw = strdup(s ? s : ""); }
    else if (a->type == JSON_BOOL) raw = strdup(a->bool_val ? "True" : "False");
    else if (a->type == JSON_NULL) raw = strdup("None");
    else raw = json_serialize(a);
    char *tr = cra_pf_trimdup(raw ? raw : "");
    free(raw);
    if (!*tr) { free(tr); return strdup("{}"); }
    return tr;
}

static char *cra_cm_seed_str(const json_node_t *a) {
    if (!a) return strdup("{}");
    if (a->type == JSON_STRING) { const char *s = json_string_value(a); return strdup(s ? s : ""); }
    if (a->type == JSON_BOOL) return strdup(a->bool_val ? "True" : "False");
    if (a->type == JSON_NULL) return strdup("None");
    return json_serialize(a);
}

static char *cra_cm_resolve_call_id(const json_node_t *raw_call_node, const json_node_t *raw_item_node,
                                    const char *fn_name, const char *seed_args, long index) {
    const char *raw_item = (raw_item_node && raw_item_node->type == JSON_STRING) ? json_string_value(raw_item_node) : NULL;
    char *emb_call = NULL, *emb_resp = NULL;
    split_responses_tool_id(raw_item, &emb_call, &emb_resp);
    const char *raw_call = (raw_call_node && raw_call_node->type == JSON_STRING) ? json_string_value(raw_call_node) : NULL;
    char *call_id = NULL;
    if (cra_pf_nonblank(raw_call)) call_id = strdup(raw_call);
    else call_id = emb_call;
    if (!cra_pf_nonblank(call_id) && emb_resp && strncmp(emb_resp, "fc_", 3) == 0 && strlen(emb_resp) > 3) {
        free(call_id);
        call_id = malloc(strlen(emb_resp) + 8);
        if (call_id) { strcpy(call_id, "call_"); strcat(call_id, emb_resp + 3); }
    }
    if (!cra_pf_nonblank(call_id)) {
        free(call_id);
        call_id = deterministic_call_id(fn_name, seed_args, (int)index);
    }
    free(emb_resp);
    if (call_id != emb_call) free(emb_call);
    if (!call_id) return strdup("");
    char *tr = cra_pf_trimdup(call_id);
    free(call_id);
    return tr;
}

static json_node_t *cra_cm_role_message(const char *role, json_node_t *content_owned, const json_node_t *phase_node) {
    json_node_t *o = json_new_object();
    json_object_set(o, "type", json_new_string("message"));
    json_object_set(o, "role", json_new_string(role));
    json_object_set(o, "content", content_owned);
    if (strcmp(role, "assistant") == 0 && phase_node && phase_node->type == JSON_STRING) {
        char *cleaned = cra_pf_trimdup(json_string_value(phase_node));
        for (char *p = cleaned; *p; p++) *p = (char)tolower((unsigned char)*p);
        if (strcmp(cleaned, "commentary") == 0 || strcmp(cleaned, "final_answer") == 0)
            json_object_set(o, "phase", json_new_string(cleaned));
        free(cleaned);
    }
    return o;
}

static double cra_cm_stored_position(const json_node_t *raw, const json_node_t *wire) {
    json_node_t *idx = json_object_get(raw, "_codex_output_index");
    if (idx && idx->type == JSON_NUMBER && idx->num_val >= 0 && idx->num_val == (double)(long)idx->num_val && idx->num_val < 2147483647.0)
        return idx->num_val;
    const char *wt = json_get_str(wire, "type", "");
    return (wt && strcmp(wt, "function_call") == 0) ? INFINITY : -1;
}

typedef struct { double pos; json_node_t *wire; } cra_cm_replay_item;

json_node_t *chat_messages_to_responses_input(const json_node_t *messages,
                                                    int is_xai_responses,
                                                    int drop_replay_item_ids,
                                                    int replay_encrypted_reasoning,
                                                    const char *current_issuer_kind,
                                                    const char *current_issuer_model,
                                                    int native_compaction_eligible) {
    (void)is_xai_responses;
    json_node_t *items = json_new_array();
    if (!messages || messages->type != JSON_ARRAY) return items;
    cra_cm_wire_state wire_state;
    memset(&wire_state, 0, sizeof(wire_state));
    char **seen_ids = NULL; size_t seen_n = 0, seen_cap = 0;
    int typed_text_only = current_issuer_kind && strcmp(current_issuer_kind, "codex_backend") == 0;
    size_t msg_count = json_array_count(messages);
    for (size_t mi = 0; mi < msg_count; mi++) {
        json_node_t *msg = json_get(messages, mi);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_get_str(msg, "role", NULL);
        if (role && strcmp(role, "tool") == 0) {
            json_node_t *tcid_node = json_object_get(msg, "tool_call_id");
            const char *raw_tcid = (tcid_node && tcid_node->type == JSON_STRING) ? json_string_value(tcid_node) : NULL;
            char *call_id = NULL, *resp_id = NULL;
            split_responses_tool_id(raw_tcid, &call_id, &resp_id);
            if (!cra_pf_nonblank(call_id)) {
                free(call_id); call_id = NULL;
                if (resp_id && strncmp(resp_id, "fc_", 3) == 0 && strlen(resp_id) > 3) {
                    call_id = malloc(strlen(resp_id) + 8);
                    if (call_id) { strcpy(call_id, "call_"); strcat(call_id, resp_id + 3); }
                }
                if (!cra_pf_nonblank(call_id) && cra_pf_nonblank(raw_tcid)) {
                    free(call_id);
                    call_id = cra_pf_trimdup(raw_tcid);
                }
            }
            free(resp_id);
            if (!cra_pf_nonblank(call_id)) { free(call_id); continue; }
            json_node_t *tool_content = json_object_get(msg, "content");
            json_node_t *output_value;
            if (tool_content && tool_content->type == JSON_ARRAY) {
                json_node_t *conv = chat_content_to_responses_parts(tool_content, "user");
                if (!conv) { free(call_id); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                if (json_array_count(conv) > 0) output_value = conv;
                else { json_free(conv); output_value = json_new_string(""); }
            } else {
                char *txt = cra_pf_pystr(tool_content);
                output_value = json_new_string(txt);
                free(txt);
            }
            char *wire_id = cra_cm_wire_for_output(&wire_state, call_id);
            free(call_id);
            json_node_t *o = json_new_object();
            json_object_set(o, "type", json_new_string("function_call_output"));
            json_object_set(o, "call_id", json_new_string(wire_id));
            json_object_set(o, "output", output_value);
            free(wire_id);
            json_array_append(items, o);
            continue;
        }
        if (!role || (strcmp(role, "user") != 0 && strcmp(role, "assistant") != 0)) continue;
        int is_assistant = strcmp(role, "assistant") == 0;
        const char *text_type = is_assistant ? "output_text" : "input_text";
        json_node_t *content_node = json_object_get(msg, "content");
        json_node_t *content_parts = NULL;
        char *content_text = NULL;
        if (content_node && content_node->type == JSON_ARRAY) {
            content_parts = chat_content_to_responses_parts(content_node, role);
            if (!content_parts) { cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
            size_t cap = 4096, len = 0;
            content_text = malloc(cap);
            if (!content_text) { json_free(content_parts); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
            content_text[0] = '\0';
            size_t cn = json_array_count(content_parts);
            for (size_t i = 0; i < cn; i++) {
                json_node_t *p = json_get(content_parts, i);
                const char *pt = p ? json_get_str(p, "type", NULL) : NULL;
                if (pt && strcmp(pt, text_type) == 0) {
                    const char *tx = json_get_str(p, "text", "");
                    size_t need = len + strlen(tx) + 1;
                    if (need > cap) {
                        size_t nc = need * 2;
                        char *g = realloc(content_text, nc);
                        if (!g) { free(content_text); json_free(content_parts); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                        content_text = g; cap = nc;
                    }
                    strcat(content_text, tx); len += strlen(tx);
                }
            }
        } else {
            content_text = cra_pf_pystr(content_node);
        }
        if (!is_assistant) {
            json_node_t *cval;
            if (content_parts && json_array_count(content_parts) > 0) cval = content_parts;
            else {
                if (content_parts) json_free(content_parts);
                content_parts = NULL;
                if (typed_text_only) {
                    cval = json_new_array();
                    json_node_t *po = json_new_object();
                    json_object_set(po, "type", json_new_string(text_type));
                    json_object_set(po, "text", json_new_string(content_text));
                    json_array_append(cval, po);
                } else cval = json_new_string(content_text);
            }
            json_array_append(items, cra_cm_role_message(role, cval, NULL));
            free(content_text);
            continue;
        }
        cra_cm_replay_item *replay = NULL; size_t replay_n = 0, replay_cap = 0;
        size_t reasoning_n0 = 0, message_n0 = 0;
        if (replay_encrypted_reasoning) {
            json_node_t *ri_list = json_object_get(msg, "codex_reasoning_items");
            if (ri_list && ri_list->type == JSON_ARRAY) {
                size_t rn = json_array_count(ri_list);
                for (size_t i = 0; i < rn; i++) {
                    json_node_t *ri = json_get(ri_list, i);
                    if (!ri || ri->type != JSON_OBJECT) continue;
                    if (!cra_pf_truthy(json_object_get(ri, "encrypted_content"))) continue;
                    const char *iid = json_get_str(ri, "id", NULL);
                    int has_iid = iid && *iid;
                    int dup = 0;
                    if (has_iid) {
                        for (size_t s = 0; s < seen_n; s++) if (strcmp(seen_ids[s], iid) == 0) { dup = 1; break; }
                    }
                    const char *rtype = json_get_str(ri, "type", NULL);
                    if (dup || (rtype && strcmp(rtype, "compaction") == 0 && !native_compaction_eligible)) continue;
                    char *item_issuer = cra_cm_canonical_issuer(json_get_str(ri, "_issuer_kind", NULL));
                    const char *item_model = json_get_str(ri, "_issuer_model", NULL);
                    int foreign_issuer = current_issuer_kind && item_issuer && strcmp(item_issuer, current_issuer_kind) != 0;
                    int foreign_model = !cra_cm_model_can_read(current_issuer_kind, item_model, current_issuer_model);
                    free(item_issuer);
                    if (foreign_issuer || foreign_model) continue;
                    json_node_t *wire = json_new_object();
                    for (size_t k = 0; k < ri->c.count; k++) {
                        const char *kk = ri->c.keys[k];
                        if (strcmp(kk, "id") == 0 || strcmp(kk, "_issuer_kind") == 0 || strcmp(kk, "_issuer_model") == 0 || strcmp(kk, "_codex_output_index") == 0) continue;
                        json_object_set(wire, kk, json_copy(ri->c.items[k]));
                    }
                    if (replay_n == replay_cap) {
                        size_t nc = replay_cap ? replay_cap * 2 : 8;
                        cra_cm_replay_item *nr = realloc(replay, nc * sizeof(cra_cm_replay_item));
                        if (!nr) { json_free(wire); free(content_text); if (content_parts) json_free(content_parts); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                        replay = nr; replay_cap = nc;
                    }
                    replay[replay_n].pos = cra_cm_stored_position(ri, wire);
                    replay[replay_n].wire = wire;
                    replay_n++;
                    reasoning_n0++;
                    if (has_iid) {
                        if (seen_n == seen_cap) {
                            size_t nc = seen_cap ? seen_cap * 2 : 8;
                            char **ns = realloc(seen_ids, nc * sizeof(char *));
                            if (!ns) { free(content_text); if (content_parts) json_free(content_parts); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                            seen_ids = ns; seen_cap = nc;
                        }
                        seen_ids[seen_n++] = strdup(iid);
                    }
                }
            }
        }
        {
            int linked = cra_pf_truthy(json_object_get(msg, "codex_reasoning_trimmed"));
            if (!linked) {
                json_node_t *ri_list = json_object_get(msg, "codex_reasoning_items");
                if (ri_list && ri_list->type == JSON_ARRAY) {
                    size_t rn = json_array_count(ri_list);
                    for (size_t i = 0; i < rn && !linked; i++) {
                        json_node_t *ri = json_get(ri_list, i);
                        if (ri && ri->type == JSON_OBJECT && cra_pf_truthy(json_object_get(ri, "encrypted_content"))) linked = 1;
                    }
                }
            }
            json_node_t *mi_list = json_object_get(msg, "codex_message_items");
            if (mi_list && mi_list->type == JSON_ARRAY) {
                size_t mn = json_array_count(mi_list);
                for (size_t i = 0; i < mn; i++) {
                    json_node_t *raw = json_get(mi_list, i);
                    if (!raw || raw->type != JSON_OBJECT) continue;
                    const char *rt = json_get_str(raw, "type", NULL);
                    const char *rr = json_get_str(raw, "role", NULL);
                    if (!rt || strcmp(rt, "message") != 0 || !rr || strcmp(rr, "assistant") != 0) continue;
                    json_node_t *norm = json_new_array();
                    json_node_t *rc = json_object_get(raw, "content");
                    if (rc && rc->type == JSON_ARRAY) {
                        size_t rcn = json_array_count(rc);
                        for (size_t k = 0; k < rcn; k++) {
                            json_node_t *part = json_get(rc, k);
                            if (!part || part->type != JSON_OBJECT) continue;
                            const char *pt = json_get_str(part, "type", NULL);
                            char *ptt = cra_pf_trimdup(pt ? pt : "");
                            int is_out = strcmp(ptt, "output_text") == 0 || strcmp(ptt, "text") == 0;
                            free(ptt);
                            if (!is_out) continue;
                            char *txt = cra_pf_pystr(json_object_get(part, "text"));
                            json_node_t *po = json_new_object();
                            json_object_set(po, "type", json_new_string("output_text"));
                            json_object_set(po, "text", json_new_string(txt));
                            free(txt);
                            json_array_append(norm, po);
                        }
                    }
                    if (json_array_count(norm) == 0) { json_free(norm); continue; }
                    json_node_t *o = json_new_object();
                    json_object_set(o, "type", json_new_string("message"));
                    json_object_set(o, "role", json_new_string("assistant"));
                    char *st = normalize_responses_message_status(json_object_get(raw, "status"), "completed");
                    json_object_set(o, "status", json_new_string(st ? st : "completed"));
                    free(st);
                    json_object_set(o, "content", norm);
                    const char *idv = json_get_str(raw, "id", NULL);
                    int force_drop = linked && idv && *idv;
                    if (!force_drop && !drop_replay_item_ids && cra_pf_nonblank(idv)) {
                        char *tid = cra_pf_trimdup(idv);
                        int keep = strlen(tid) <= 64;
                        if (keep && current_issuer_kind && strcmp(current_issuer_kind, "codex_backend") == 0 && strncmp(tid, "msg", 3) != 0) keep = 0;
                        if (keep) json_object_set(o, "id", json_new_string(tid));
                        free(tid);
                    }
                    const char *phase = json_get_str(raw, "phase", NULL);
                    if (cra_pf_nonblank(phase)) {
                        char *tp = cra_pf_trimdup(phase);
                        json_object_set(o, "phase", json_new_string(tp));
                        free(tp);
                    }
                    if (replay_n == replay_cap) {
                        size_t nc = replay_cap ? replay_cap * 2 : 8;
                        cra_cm_replay_item *nr = realloc(replay, nc * sizeof(cra_cm_replay_item));
                        if (!nr) { json_free(o); if (content_parts) json_free(content_parts); free(content_text); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                        replay = nr; replay_cap = nc;
                    }
                    replay[replay_n].pos = cra_cm_stored_position(raw, o);
                    replay[replay_n].wire = o;
                    replay_n++;
                    message_n0++;
                }
            }
        }
        json_node_t *fallback = NULL;
        int fallback_empty_str = 0;
        if (message_n0 == 0) {
            if (content_parts && json_array_count(content_parts) > 0) fallback = content_parts;
            else if (cra_pf_nonblank(content_text)) fallback = json_new_string(content_text);
            else if (reasoning_n0 > 0) { fallback = json_new_string(""); fallback_empty_str = 1; }
            if (!fallback && content_parts) { json_free(content_parts); content_parts = NULL; }
        }
        long start_index = (long)json_array_count(items) + (long)reasoning_n0 + (long)message_n0 + (fallback ? 1 : 0);
        size_t tool_replay_start = replay_n;
        json_node_t *tc_list = json_object_get(msg, "tool_calls");
        if (tc_list && tc_list->type == JSON_ARRAY) {
            size_t tn = json_array_count(tc_list);
            for (size_t i = 0; i < tn; i++) {
                json_node_t *tc = json_get(tc_list, i);
                if (!tc || tc->type != JSON_OBJECT) continue;
                json_node_t *fn = json_object_get(tc, "function");
                if (fn && fn->type != JSON_OBJECT) { free(content_text); if (content_parts) json_free(content_parts); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                const char *fn_name = fn ? json_get_str(fn, "name", NULL) : NULL;
                if (!cra_pf_nonblank(fn_name)) continue;
                long index = start_index + (long)(replay_n - tool_replay_start);
                char *seed_args = cra_cm_seed_str(fn ? json_object_get(fn, "arguments") : NULL);
                char *resolved = cra_cm_resolve_call_id(json_object_get(tc, "call_id"), json_object_get(tc, "id"), fn_name, seed_args, index);
                free(seed_args);
                char *wire_call = cra_cm_wire_for_call(&wire_state, resolved);
                free(resolved);
                char *cname = cra_pf_coerce_tool_name(fn_name);
                char *args_out = cra_cm_coerce_arguments(fn ? json_object_get(fn, "arguments") : NULL);
                json_node_t *o = json_new_object();
                json_object_set(o, "type", json_new_string("function_call"));
                json_object_set(o, "call_id", json_new_string(wire_call));
                json_object_set(o, "name", json_new_string(cname));
                json_object_set(o, "arguments", json_new_string(args_out));
                free(wire_call); free(cname); free(args_out);
                if (replay_n == replay_cap) {
                    size_t nc = replay_cap ? replay_cap * 2 : 8;
                    cra_cm_replay_item *nr = realloc(replay, nc * sizeof(cra_cm_replay_item));
                    if (!nr) { json_free(o); free(content_text); if (content_parts) json_free(content_parts); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                    replay = nr; replay_cap = nc;
                }
                replay[replay_n].pos = cra_cm_stored_position(tc, o);
                replay[replay_n].wire = o;
                replay_n++;
            }
        }
        size_t tool_n0 = replay_n - tool_replay_start;
        for (size_t i = 1; i < replay_n; i++) {
            cra_cm_replay_item tmp = replay[i];
            size_t j = i;
            while (j > 0 && replay[j-1].pos > tmp.pos) { replay[j] = replay[j-1]; j--; }
            replay[j] = tmp;
        }
        if (fallback && !(fallback_empty_str && tool_n0 > 0)) {
            json_node_t *follower_content;
            if (fallback_empty_str) {
                if (typed_text_only) {
                    follower_content = json_new_array();
                    json_node_t *po = json_new_object();
                    json_object_set(po, "type", json_new_string(text_type));
                    json_object_set(po, "text", json_new_string(" "));
                    json_array_append(follower_content, po);
                } else follower_content = json_new_string(" ");
                json_free(fallback);
            } else if (fallback->type == JSON_STRING && typed_text_only) {
                follower_content = json_new_array();
                json_node_t *po = json_new_object();
                json_object_set(po, "type", json_new_string(text_type));
                json_object_set(po, "text", json_new_string(json_string_value(fallback)));
                json_array_append(follower_content, po);
                json_free(fallback);
            } else follower_content = fallback;
            json_node_t *follower = cra_cm_role_message("assistant", follower_content, json_object_get(msg, "phase"));
            size_t insert_at = replay_n;
            for (size_t i = 0; i < replay_n; i++) {
                const char *wt = json_get_str(replay[i].wire, "type", NULL);
                if (wt && strcmp(wt, "function_call") == 0) { insert_at = i; break; }
            }
            if (replay_n == replay_cap) {
                size_t nc = replay_cap ? replay_cap * 2 : 8;
                cra_cm_replay_item *nr = realloc(replay, nc * sizeof(cra_cm_replay_item));
                if (!nr) { json_free(follower); free(content_text); cra_cm_wire_free(&wire_state); json_free(items); return NULL; }
                replay = nr; replay_cap = nc;
            }
            for (size_t i = replay_n; i > insert_at; i--) replay[i] = replay[i-1];
            replay[insert_at].pos = 0;
            replay[insert_at].wire = follower;
            replay_n++;
        } else if (fallback && fallback_empty_str) {
            json_free(fallback);
        }
        for (size_t i = 0; i < replay_n; i++) json_array_append(items, replay[i].wire);
        free(replay);
        if (content_parts && fallback != content_parts) json_free(content_parts);
        free(content_text);
    }
    for (size_t s = 0; s < seen_n; s++) free(seen_ids[s]);
    free(seen_ids);
    cra_cm_wire_free(&wire_state);
    return items;
}

/* ── _preflight_codex_input_items ──────────────────────────────────────── */
static char *cra_pf_trimdup(const char *s) {
    if (!s) return strdup("");
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len-1])) len--;
    return strndup(s, len);
}

static int cra_pf_nonblank(const char *s) {
    if (!s) return 0;
    while (*s && isspace((unsigned char)*s)) s++;
    return *s != '\0';
}

static char *cra_pf_pystr(const json_node_t *v) {
    if (!v) return strdup("");
    switch (v->type) {
        case JSON_STRING: { const char *s = json_string_value(v); return strdup(s ? s : ""); }
        case JSON_NULL: return strdup("");
        case JSON_BOOL: return strdup(v->bool_val ? "True" : "False");
        default: return json_serialize(v);
    }
}

static char *cra_pf_coerce_tool_name(const char *name) {
    if (!name) return strdup("fn");
    size_t len = strlen(name);
    int valid = len >= 1 && len <= 64;
    for (size_t i = 0; valid && i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (!isalnum(c) && c != '_' && c != '-') valid = 0;
    }
    if (valid) return strdup(name);
    char *tmp = cra_pf_trimdup(name);
    char *out = malloc(strlen(tmp) + 1);
    if (!out) { free(tmp); return strdup("fn"); }
    size_t w = 0;
    int prev_us = 0;
    for (char *p = tmp; *p; p++) {
        unsigned char c = (unsigned char)*p;
        char oc = (isalnum(c) || c == '_' || c == '-') ? (char)c : '_';
        if (oc == '_') { if (prev_us) continue; prev_us = 1; } else prev_us = 0;
        out[w++] = oc;
    }
    while (w > 0 && out[w-1] == '_') w--;
    size_t start = 0;
    while (start < w && out[start] == '_') start++;
    size_t outlen = w - start;
    if (outlen > 64) outlen = 64;
    char *res = strndup(out + start, outlen);
    free(tmp); free(out);
    if (!res || !*res) { free(res); return strdup("fn"); }
    return res;
}

static char *cra_pf_unsupported_media(const char *url) {
    if (!url) return NULL;
    const char *comma = strchr(url, ',');
    size_t limit = comma ? (size_t)(comma - url) : strlen(url);
    char header[256];
    if (limit >= sizeof(header)) limit = sizeof(header) - 1;
    for (size_t i = 0; i < limit; i++) header[i] = (char)tolower((unsigned char)url[i]);
    header[limit] = '\0';
    if (strncmp(header, "data:image/", 11) != 0) return NULL;
    const char *st = header + 11;
    const char *semi = strchr(st, ';');
    size_t sl = semi ? (size_t)(semi - st) : strlen(st);
    while (sl > 0 && isspace((unsigned char)st[sl-1])) sl--;
    while (*st && isspace((unsigned char)*st)) { st++; if (sl) sl--; }
    char subtype[48];
    if (sl == 0) return strdup("image/unknown");
    if (sl >= sizeof(subtype)) sl = sizeof(subtype) - 1;
    memcpy(subtype, st, sl); subtype[sl] = '\0';
    char media[80];
    if (strcmp(subtype, "jpg") == 0) snprintf(media, sizeof(media), "image/jpeg");
    else snprintf(media, sizeof(media), "image/%s", subtype);
    if (strcmp(media, "image/jpeg")==0 || strcmp(media, "image/png")==0 ||
        strcmp(media, "image/gif")==0 || strcmp(media, "image/webp")==0) return NULL;
    return strdup(media);
}

static json_node_t *cra_pf_input_image(const json_node_t *part, const char *role, int keep_empty_url) {
    if (role && strcmp(role, "assistant") == 0) {
        json_node_t *o = json_new_object();
        json_object_set(o, "type", json_new_string("output_text"));
        json_object_set(o, "text", json_new_string("[Assistant image omitted during replay]"));
        return o;
    }
    json_node_t *un = json_object_get(part, "image_url");
    const char *detail = json_get_str(part, "detail", NULL);
    const char *url = "";
    if (un && un->type == JSON_STRING) url = json_string_value(un);
    else if (un && un->type == JSON_OBJECT) {
        url = json_get_str(un, "url", "");
        const char *dd = json_get_str(un, "detail", NULL);
        if (dd) detail = dd;
    }
    if (!url) url = "";
    if (!*url && !keep_empty_url) return NULL;
    char *unsupported = cra_pf_unsupported_media(url);
    if (unsupported) {
        char msg[176];
        snprintf(msg, sizeof(msg), "[image omitted: %s is not a supported image format]", unsupported);
        free(unsupported);
        json_node_t *o = json_new_object();
        json_object_set(o, "type", json_new_string("input_text"));
        json_object_set(o, "text", json_new_string(msg));
        return o;
    }
    json_node_t *o = json_new_object();
    json_object_set(o, "type", json_new_string("input_image"));
    json_object_set(o, "image_url", json_new_string(url));
    if (detail && cra_pf_nonblank(detail)) {
        char *dt = cra_pf_trimdup(detail);
        json_object_set(o, "detail", json_new_string(dt));
        free(dt);
    }
    return o;
}

static char *cra_pf_sanitize(const char *text, int sanitize_harmony) {
    if (!text) text = "";
    return sanitize_harmony ? neutralize_harmony_tokens(text) : strdup(text);
}

json_node_t *preflight_codex_input_items(const json_node_t *raw_items,
                                               int drop_replay_item_ids, int sanitize_harmony,
                                               char *err_buf, size_t err_len) {
    if (!raw_items || raw_items->type != JSON_ARRAY) {
        if (err_buf) snprintf(err_buf, err_len, "Codex Responses input must be a list of input items.");
        return NULL;
    }
    json_node_t *normalized = json_new_array();
    char **seen = NULL; size_t seen_n = 0, seen_cap = 0;
    size_t n = json_array_count(raw_items);
    for (size_t idx = 0; idx < n; idx++) {
        json_node_t *item = json_get(raw_items, idx);
        if (!item || item->type != JSON_OBJECT) {
            if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] must be an object.", idx);
            json_free(normalized); goto pf_fail;
        }
        const char *item_type = json_get_str(item, "type", NULL);
        if (item_type && strcmp(item_type, "function_call") == 0) {
            const char *call_id = json_get_str(item, "call_id", NULL);
            const char *name = json_get_str(item, "name", NULL);
            if (!cra_pf_nonblank(call_id)) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] function_call is missing call_id.", idx); json_free(normalized); goto pf_fail; }
            if (!cra_pf_nonblank(name)) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] function_call is missing name.", idx); json_free(normalized); goto pf_fail; }
            json_node_t *a = json_object_get(item, "arguments");
            char *args = NULL;
            if (!a) args = strdup("{}");
            else if (a->type == JSON_OBJECT) args = json_dumps_default(a);
            else if (a->type == JSON_STRING) { char *tr = cra_pf_trimdup(json_string_value(a)); args = (*tr) ? tr : strdup("{}"); if (args != tr) free(tr); }
            else if (a->type == JSON_BOOL) args = strdup(a->bool_val ? "True" : "False");
            else if (a->type == JSON_NULL) args = strdup("None");
            else args = json_serialize(a);
            char *args_trim = cra_pf_trimdup(args ? args : "{}");
            if (!*args_trim) { free(args_trim); args_trim = strdup("{}"); }
            char *san = cra_pf_sanitize(args_trim, sanitize_harmony);
            char *cid = cra_pf_trimdup(call_id);
            char *cname = cra_pf_coerce_tool_name(name);
            json_node_t *o = json_new_object();
            json_object_set(o, "type", json_new_string("function_call"));
            json_object_set(o, "call_id", json_new_string(cid));
            json_object_set(o, "name", json_new_string(cname));
            json_object_set(o, "arguments", json_new_string(san ? san : "{}"));
            free(args); free(args_trim); free(san); free(cid); free(cname);
            json_array_append(normalized, o);
            continue;
        }
        if (item_type && strcmp(item_type, "function_call_output") == 0) {
            const char *call_id = json_get_str(item, "call_id", NULL);
            if (!cra_pf_nonblank(call_id)) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] function_call_output is missing call_id.", idx); json_free(normalized); goto pf_fail; }
            json_node_t *output = json_object_get(item, "output");
            char *cid = cra_pf_trimdup(call_id);
            json_node_t *o = json_new_object();
            json_object_set(o, "type", json_new_string("function_call_output"));
            json_object_set(o, "call_id", json_new_string(cid));
            free(cid);
            if (output && output->type == JSON_ARRAY) {
                json_node_t *cleaned = json_new_array();
                size_t cn = json_array_count(output);
                for (size_t k = 0; k < cn; k++) {
                    json_node_t *part = json_get(output, k);
                    if (!part || part->type != JSON_OBJECT) continue;
                    const char *pt = json_get_str(part, "type", NULL);
                    if (pt && strcmp(pt, "input_text") == 0) {
                        const char *tx = json_get_str(part, "text", NULL);
                        if (tx && *tx) {
                            char *san = cra_pf_sanitize(tx, sanitize_harmony);
                            json_node_t *po = json_new_object();
                            json_object_set(po, "type", json_new_string("input_text"));
                            json_object_set(po, "text", json_new_string(san ? san : ""));
                            free(san);
                            json_array_append(cleaned, po);
                        }
                    } else if (pt && strcmp(pt, "input_image") == 0) {
                        json_node_t *iu = json_object_get(part, "image_url");
                        int nonempty = 0;
                        if (iu && iu->type == JSON_STRING && *json_string_value(iu)) nonempty = 1;
                        if (nonempty) {
                            json_node_t *im = cra_pf_input_image(part, "user", 0);
                            json_array_append(cleaned, im ? im : json_new_null());
                        }
                    }
                }
                if (json_array_count(cleaned) > 0) json_object_set(o, "output", cleaned);
                else { json_free(cleaned); json_object_set(o, "output", json_new_string("")); }
            } else {
                char *txt = cra_pf_pystr(output);
                char *san = cra_pf_sanitize(txt, sanitize_harmony);
                json_object_set(o, "output", json_new_string(san ? san : ""));
                free(txt); free(san);
            }
            json_array_append(normalized, o);
            continue;
        }
        if (item_type && (strcmp(item_type, "reasoning") == 0 || strcmp(item_type, "compaction") == 0)) {
            const char *enc = json_get_str(item, "encrypted_content", NULL);
            if (!enc || !*enc) continue;
            if (strcmp(item_type, "compaction") == 0) {
                json_node_t *o = json_new_object();
                json_object_set(o, "type", json_new_string("compaction"));
                json_object_set(o, "encrypted_content", json_new_string(enc));
                json_array_append(normalized, o);
                continue;
            }
            const char *iid = json_get_str(item, "id", NULL);
            if (iid && *iid) {
                int dup = 0;
                for (size_t s = 0; s < seen_n; s++) if (strcmp(seen[s], iid) == 0) { dup = 1; break; }
                if (dup) continue;
                if (seen_n == seen_cap) {
                    size_t nc = seen_cap ? seen_cap * 2 : 8;
                    char **ns = realloc(seen, nc * sizeof(char *));
                    if (!ns) { json_free(normalized); goto pf_fail; }
                    seen = ns; seen_cap = nc;
                }
                seen[seen_n++] = strdup(iid);
            }
            json_node_t *o = json_new_object();
            json_object_set(o, "type", json_new_string("reasoning"));
            json_object_set(o, "encrypted_content", json_new_string(enc));
            json_node_t *summary = json_object_get(item, "summary");
            if (summary && summary->type == JSON_ARRAY)
                json_object_set(o, "summary", sanitize_harmony ? neutralize_harmony_structure(summary) : json_copy(summary));
            else
                json_object_set(o, "summary", json_new_array());
            json_array_append(normalized, o);
            continue;
        }
        int replayed = 0;
        if (item_type && strcmp(item_type, "message") == 0) {
            const char *role0 = json_get_str(item, "role", NULL);
            json_node_t *content0 = json_object_get(item, "content");
            if (role0 && strcmp(role0, "assistant") == 0 && content0 && content0->type == JSON_ARRAY &&
                (json_object_get(item, "id") || json_object_get(item, "status"))) replayed = 1;
            if (replayed) {
                json_node_t *norm = json_new_array();
                size_t cn = json_array_count(content0);
                for (size_t k = 0; k < cn; k++) {
                    json_node_t *part = json_get(content0, k);
                    if (!part || part->type != JSON_OBJECT) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] message content[%zu] must be an object.", idx, k); json_free(norm); json_free(normalized); goto pf_fail; }
                    const char *pt = json_get_str(part, "type", NULL);
                    if (!pt || (strcmp(pt, "output_text") != 0 && strcmp(pt, "text") != 0)) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] message content[%zu] has unsupported type.", idx, k); json_free(norm); json_free(normalized); goto pf_fail; }
                    char *txt = cra_pf_pystr(json_object_get(part, "text"));
                    char *san = cra_pf_sanitize(txt, sanitize_harmony);
                    json_node_t *po = json_new_object();
                    json_object_set(po, "type", json_new_string("output_text"));
                    json_object_set(po, "text", json_new_string(san ? san : ""));
                    free(txt); free(san);
                    json_array_append(norm, po);
                }
                if (json_array_count(norm) == 0) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] message item must contain at least one text part.", idx); json_free(norm); json_free(normalized); goto pf_fail; }
                json_node_t *o = json_new_object();
                json_object_set(o, "type", json_new_string("message"));
                json_object_set(o, "role", json_new_string("assistant"));
                char *st = normalize_responses_message_status(json_object_get(item, "status"), "completed");
                json_object_set(o, "status", json_new_string(st ? st : "completed"));
                free(st);
                json_object_set(o, "content", norm);
                const char *idv = json_get_str(item, "id", NULL);
                if (!drop_replay_item_ids && cra_pf_nonblank(idv)) {
                    char *tid = cra_pf_trimdup(idv);
                    if (strlen(tid) <= 64) json_object_set(o, "id", json_new_string(tid));
                    free(tid);
                }
                const char *phase = json_get_str(item, "phase", NULL);
                if (cra_pf_nonblank(phase)) {
                    char *tp = cra_pf_trimdup(phase);
                    json_object_set(o, "phase", json_new_string(tp));
                    free(tp);
                }
                json_array_append(normalized, o);
                continue;
            }
        }
        {
            const char *role = json_get_str(item, "role", NULL);
            if (!role || (strcmp(role, "user") != 0 && strcmp(role, "assistant") != 0 && strcmp(role, "developer") != 0)) {
                if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu] has unsupported item shape.", idx);
                json_free(normalized); goto pf_fail;
            }
            json_node_t *content = json_object_get(item, "content");
            const char *text_type = (strcmp(role, "assistant") == 0) ? "output_text" : "input_text";
            json_node_t *o = json_new_object();
            json_object_set(o, "type", json_new_string("message"));
            json_object_set(o, "role", json_new_string(role));
            if (content && content->type == JSON_ARRAY) {
                json_node_t *validated = json_new_array();
                size_t cn = json_array_count(content);
                for (size_t k = 0; k < cn; k++) {
                    json_node_t *part = json_get(content, k);
                    if (part && part->type == JSON_STRING) {
                        const char *sv = json_string_value(part);
                        if (sv && *sv) {
                            char *san = cra_pf_sanitize(sv, sanitize_harmony);
                            json_node_t *po = json_new_object();
                            json_object_set(po, "type", json_new_string(text_type));
                            json_object_set(po, "text", json_new_string(san ? san : ""));
                            free(san);
                            json_array_append(validated, po);
                        }
                        continue;
                    }
                    if (!part || part->type != JSON_OBJECT) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu].content[%zu] must be an object or string.", idx, k); json_free(validated); json_free(o); json_free(normalized); goto pf_fail; }
                    char ptype[64];
                    cra_normalize_ptype(json_get_str(part, "type", ""), ptype, sizeof(ptype));
                    if (strcmp(ptype, "text") == 0 || strcmp(ptype, "input_text") == 0 || strcmp(ptype, "output_text") == 0) {
                        char *txt = cra_pf_pystr(json_object_get(part, "text"));
                        char *san = cra_pf_sanitize(txt, sanitize_harmony);
                        json_node_t *po = json_new_object();
                        json_object_set(po, "type", json_new_string(text_type));
                        json_object_set(po, "text", json_new_string(san ? san : ""));
                        free(txt); free(san);
                        json_array_append(validated, po);
                    } else if (strcmp(ptype, "image_url") == 0 || strcmp(ptype, "input_image") == 0) {
                        json_node_t *im = cra_pf_input_image(part, role, 1);
                        if (im) json_array_append(validated, im);
                    } else {
                        if (err_buf) snprintf(err_buf, err_len, "Codex Responses input[%zu].content[%zu] has unsupported type.", idx, k);
                        json_free(validated); json_free(o); json_free(normalized); goto pf_fail;
                    }
                }
                json_object_set(o, "content", validated);
            } else {
                char *txt = cra_pf_pystr(content);
                char *san = cra_pf_sanitize(txt, sanitize_harmony);
                json_object_set(o, "content", json_new_string(san ? san : ""));
                free(txt); free(san);
            }
            if (strcmp(role, "assistant") == 0) {
                const char *phase = json_get_str(item, "phase", NULL);
                if (phase) {
                    char *cleaned = cra_pf_trimdup(phase);
                    for (char *q = cleaned; *q; q++) *q = (char)tolower((unsigned char)*q);
                    if (strcmp(cleaned, "commentary") == 0 || strcmp(cleaned, "final_answer") == 0)
                        json_object_set(o, "phase", json_new_string(cleaned));
                    free(cleaned);
                }
            }
            json_array_append(normalized, o);
        }
    }
    for (size_t s = 0; s < seen_n; s++) free(seen[s]);
    free(seen);
    return normalized;
pf_fail:
    for (size_t s = 0; s < seen_n; s++) free(seen[s]);
    free(seen);
    return NULL;
}

/* ── _preflight_codex_api_kwargs ───────────────────────────────────────── */
static const char *BUILTIN_TOOL_TYPES[] = {"web_search","web_search_preview","file_search","code_interpreter","image_generation","computer_use_preview","local_shell"};

static int cra_pf_truthy(const json_node_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0;
        case JSON_STRING: { const char *s = json_string_value(v); return s && *s; }
        case JSON_ARRAY: return json_array_count(v) > 0;
        case JSON_OBJECT: return v->c.count > 0;
    }
    return 0;
}

static void cra_pf_strip_slash_enum(json_node_t *node) {
    if (!node) return;
    if (node->type == JSON_OBJECT) {
        size_t n = node->c.count;
        json_node_t **kids = malloc((n ? n : 1) * sizeof(json_node_t *));
        if (kids) {
            for (size_t i = 0; i < n; i++) kids[i] = node->c.items[i];
            for (size_t i = 0; i < n; i++) cra_pf_strip_slash_enum(kids[i]);
            free(kids);
        }
        json_node_t *en = json_object_get(node, "enum");
        if (en && en->type == JSON_ARRAY) {
            size_t en_n = json_array_count(en);
            for (size_t i = 0; i < en_n; i++) {
                json_node_t *el = json_get(en, i);
                if (el && el->type == JSON_STRING) {
                    const char *s = json_string_value(el);
                    if (s && strchr(s, '/')) { json_obj_del(node, "enum"); break; }
                }
            }
        }
    } else if (node->type == JSON_ARRAY) {
        size_t n = json_array_count(node);
        for (size_t i = 0; i < n; i++) cra_pf_strip_slash_enum(json_get(node, i));
    }
}

json_node_t *preflight_codex_api_kwargs(const json_node_t *api_kwargs,
                                              int allow_stream, int drop_replay_item_ids,
                                              int sanitize_harmony,
                                              char *err_buf, size_t err_len) {
    if (!api_kwargs || api_kwargs->type != JSON_OBJECT) {
        if (err_buf) snprintf(err_buf, err_len, "Codex Responses request must be a dict.");
        return NULL;
    }
    int has_developer = 0;
    json_node_t *raw_input = json_object_get(api_kwargs, "input");
    if (raw_input && raw_input->type == JSON_ARRAY) {
        size_t rn = json_array_count(raw_input);
        for (size_t i = 0; i < rn && !has_developer; i++) {
            json_node_t *it = json_get(raw_input, i);
            if (!it || it->type != JSON_OBJECT) continue;
            json_node_t *tnode = json_object_get(it, "type");
            int type_ok = !tnode || tnode->type == JSON_NULL ||
                          (tnode->type == JSON_STRING && strcmp(json_string_value(tnode), "message") == 0);
            const char *role = json_get_str(it, "role", NULL);
            if (type_ok && role && strcmp(role, "developer") == 0) has_developer = 1;
        }
    }
    const char *req_main[] = {"model", "input"};
    for (int i = 0; i < 2; i++) {
        if (!json_object_get(api_kwargs, req_main[i])) {
            if (err_buf) snprintf(err_buf, err_len, "Codex Responses request missing required field(s): %s.", req_main[i]);
            return NULL;
        }
    }
    if (!has_developer && !json_object_get(api_kwargs, "instructions")) {
        if (err_buf) snprintf(err_buf, err_len, "Codex Responses request missing required field(s): instructions.");
        return NULL;
    }
    const char *model_raw = json_get_str(api_kwargs, "model", NULL);
    if (!cra_pf_nonblank(model_raw)) {
        if (err_buf) snprintf(err_buf, err_len, "Codex Responses request 'model' must be a non-empty string.");
        return NULL;
    }
    char *model = cra_pf_trimdup(model_raw);
    json_node_t *normalized_input = preflight_codex_input_items(raw_input, drop_replay_item_ids, sanitize_harmony, err_buf, err_len);
    if (!normalized_input) { free(model); return NULL; }
    json_node_t *normalized = json_new_object();
    json_object_set(normalized, "model", json_new_string(model));
    {
        char *raw_ins = cra_pf_pystr(json_object_get(api_kwargs, "instructions"));
        char *ins_trim = cra_pf_trimdup(raw_ins);
        free(raw_ins);
        if (*ins_trim || !has_developer) {
            const char *ins_val = *ins_trim ? ins_trim : SLERMES_DISPLAY_NAME;
            char *ins = cra_pf_sanitize(ins_val, sanitize_harmony);
            json_object_set(normalized, "instructions", json_new_string(ins ? ins : ""));
            free(ins);
        }
        free(ins_trim);
    }
    json_object_set(normalized, "input", normalized_input);
    json_object_set(normalized, "store", json_new_bool(0));
    json_node_t *tools = json_object_get(api_kwargs, "tools");
    if (tools && tools->type != JSON_NULL) {
        if (tools->type != JSON_ARRAY) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses request 'tools' must be a list when provided."); json_free(normalized); free(model); return NULL; }
        json_node_t *normalized_tools = json_new_array();
        size_t tn = json_array_count(tools);
        for (size_t i = 0; i < tn; i++) {
            json_node_t *tool = json_get(tools, i);
            if (!tool || tool->type != JSON_OBJECT) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses tools[%zu] must be an object.", i); json_free(normalized_tools); json_free(normalized); free(model); return NULL; }
            const char *tt = json_get_str(tool, "type", NULL);
            int builtin = 0;
            if (tt) { for (int b = 0; b < 7; b++) if (strcmp(tt, BUILTIN_TOOL_TYPES[b]) == 0) { builtin = 1; break; } }
            if (builtin) { json_array_append(normalized_tools, json_copy(tool)); continue; }
            if (!tt || strcmp(tt, "function") != 0) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses tools[%zu] has unsupported type.", i); json_free(normalized_tools); json_free(normalized); free(model); return NULL; }
            const char *name = json_get_str(tool, "name", NULL);
            json_node_t *params = json_object_get(tool, "parameters");
            if (!cra_pf_nonblank(name)) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses tools[%zu] is missing a valid name.", i); json_free(normalized_tools); json_free(normalized); free(model); return NULL; }
            if (!params || params->type != JSON_OBJECT) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses tools[%zu] is missing valid parameters.", i); json_free(normalized_tools); json_free(normalized); free(model); return NULL; }
            char *ntrim = cra_pf_trimdup(name);
            char *desc = cra_pf_pystr(json_object_get(tool, "description"));
            int strict = cra_pf_truthy(json_object_get(tool, "strict"));
            json_node_t *o = json_new_object();
            json_object_set(o, "type", json_new_string("function"));
            json_object_set(o, "name", json_new_string(ntrim));
            json_object_set(o, "description", json_new_string(desc));
            json_object_set(o, "strict", json_new_bool(strict));
            json_object_set(o, "parameters", json_copy(params));
            free(ntrim); free(desc);
            json_array_append(normalized_tools, o);
        }
        if (sanitize_harmony) {
            json_node_t *ns = neutralize_harmony_structure(normalized_tools);
            json_free(normalized_tools);
            if (!ns) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses tools contain reserved harmony tokens."); json_free(normalized); free(model); return NULL; }
            normalized_tools = ns;
        }
        json_object_set(normalized, "tools", normalized_tools);
    }
    json_node_t *store = json_object_get(api_kwargs, "store");
    if (store && !(store->type == JSON_BOOL && !store->bool_val)) {
        if (err_buf) snprintf(err_buf, err_len, "Codex Responses contract requires 'store' to be false.");
        json_free(normalized); free(model); return NULL;
    }
    json_node_t *reasoning = json_object_get(api_kwargs, "reasoning");
    if (reasoning && reasoning->type == JSON_OBJECT) json_object_set(normalized, "reasoning", json_copy(reasoning));
    json_node_t *include = json_object_get(api_kwargs, "include");
    if (include && include->type == JSON_ARRAY) json_object_set(normalized, "include", json_copy(include));
    const char *st = json_get_str(api_kwargs, "service_tier", NULL);
    if (cra_pf_nonblank(st)) { char *tr = cra_pf_trimdup(st); json_object_set(normalized, "service_tier", json_new_string(tr)); free(tr); }
    json_node_t *text_node = json_object_get(api_kwargs, "text");
    if (text_node && text_node->type == JSON_OBJECT && text_node->c.count > 0) json_object_set(normalized, "text", json_copy(text_node));
    json_node_t *mot = json_object_get(api_kwargs, "max_output_tokens");
    if (mot && mot->type == JSON_NUMBER && mot->num_val > 0) json_object_set(normalized, "max_output_tokens", json_new_number((double)(long)mot->num_val));
    else if (mot && mot->type == JSON_BOOL && mot->bool_val) json_object_set(normalized, "max_output_tokens", json_new_number(1));
    json_node_t *to = json_object_get(api_kwargs, "timeout");
    if (to && to->type == JSON_NUMBER && to->num_val > 0 && to->num_val < 1e308) json_object_set(normalized, "timeout", json_new_number(to->num_val));
    json_node_t *temp = json_object_get(api_kwargs, "temperature");
    if (temp && temp->type == JSON_NUMBER) json_object_set(normalized, "temperature", json_new_number(temp->num_val));
    else if (temp && temp->type == JSON_BOOL) json_object_set(normalized, "temperature", json_new_number(temp->bool_val ? 1 : 0));
    const char *pt_keys[] = {"tool_choice","parallel_tool_calls","prompt_cache_key","prompt_cache_retention"};
    for (int i = 0; i < 4; i++) {
        json_node_t *v = json_object_get(api_kwargs, pt_keys[i]);
        if (v && v->type != JSON_NULL) json_object_set(normalized, pt_keys[i], json_copy(v));
    }
    json_node_t *cm = json_object_get(api_kwargs, "context_management");
    if (cm && cm->type == JSON_ARRAY && json_array_count(cm) > 0) json_object_set(normalized, "context_management", json_copy(cm));
    json_node_t *eh = json_object_get(api_kwargs, "extra_headers");
    if (eh && eh->type != JSON_NULL) {
        if (eh->type != JSON_OBJECT) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses request 'extra_headers' must be an object."); json_free(normalized); free(model); return NULL; }
        json_node_t *nh = json_new_object();
        int bad_key = 0;
        for (size_t i = 0; i < eh->c.count; i++) {
            if (!cra_pf_nonblank(eh->c.keys[i])) { bad_key = 1; break; }
            json_node_t *hv = eh->c.items[i];
            if (!hv || hv->type == JSON_NULL) continue;
            char *hk = cra_pf_trimdup(eh->c.keys[i]);
            char *hval = cra_pf_pystr(hv);
            json_object_set(nh, hk, json_new_string(hval));
            free(hk); free(hval);
        }
        if (bad_key) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses request 'extra_headers' keys must be non-empty strings."); json_free(nh); json_free(normalized); free(model); return NULL; }
        if (nh->c.count > 0) json_object_set(normalized, "extra_headers", nh);
        else json_free(nh);
    }
    json_node_t *eb = json_object_get(api_kwargs, "extra_body");
    if (eb && eb->type != JSON_NULL) {
        if (eb->type != JSON_OBJECT) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses request 'extra_body' must be an object."); json_free(normalized); free(model); return NULL; }
        if (eb->c.count > 0) json_object_set(normalized, "extra_body", json_copy(eb));
    }
    json_node_t *stream = json_object_get(api_kwargs, "stream");
    if (!allow_stream) {
        if (stream) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses stream flag is only allowed in fallback streaming requests."); json_free(normalized); free(model); return NULL; }
    } else if (stream && stream->type != JSON_NULL) {
        if (!(stream->type == JSON_BOOL && stream->bool_val)) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses 'stream' must be true when set."); json_free(normalized); free(model); return NULL; }
        json_object_set(normalized, "stream", json_new_bool(1));
    }
    {
        const char *mraw = model_raw ? model_raw : "";
        char mlow[16];
        size_t ml = strlen(mraw);
        int is_xai = 0;
        if (ml >= 5) {
            for (int i = 0; i < 5; i++) mlow[i] = (char)tolower((unsigned char)mraw[i]);
            if (strncmp(mlow, "grok-", 5) == 0) is_xai = 1;
        }
        if (!is_xai && ml >= 10) {
            char mlow10[11];
            for (int i = 0; i < 10; i++) mlow10[i] = (char)tolower((unsigned char)mraw[i]);
            mlow10[10] = '\0';
            if (strcmp(mlow10, "x-ai/grok-") == 0) is_xai = 1;
        }
        json_node_t *ntools = json_object_get(normalized, "tools");
        if (is_xai && ntools && json_array_count(ntools) > 0) cra_pf_strip_slash_enum(ntools);
    }
    {
        static const char *allowed[] = {"model","instructions","input","tools","store","extra_headers","extra_body","reasoning","include","service_tier","text","max_output_tokens","timeout","temperature","tool_choice","parallel_tool_calls","prompt_cache_key","prompt_cache_retention","context_management",NULL};
        for (size_t i = 0; i < api_kwargs->c.count; i++) {
            const char *k = api_kwargs->c.keys[i];
            int ok = 0;
            for (int a = 0; allowed[a]; a++) if (strcmp(k, allowed[a]) == 0) { ok = 1; break; }
            if (!ok && allow_stream && strcmp(k, "stream") == 0) ok = 1;
            if (!ok) { if (err_buf) snprintf(err_buf, err_len, "Codex Responses request has unsupported field(s): %s.", k); json_free(normalized); free(model); return NULL; }
        }
    }
    free(model);
    return normalized;
}

static void cra_hostname_of(const char *url, char *out, size_t cap) {
    out[0] = '\0';
    if (!url) return;
    const char *sep = strstr(url, "://");
    if (!sep) return;
    const char *auth = sep + 3;
    const char *auth_end = auth;
    while (*auth_end && *auth_end != '/' && *auth_end != '?' && *auth_end != '#') auth_end++;
    const char *at = NULL;
    for (const char *p = auth; p < auth_end; p++) if (*p == '@') at = p;
    const char *hp = at ? at + 1 : auth;
    const char *hend = auth_end;
    if (hp < hend && *hp == '[') {
        const char *cb = memchr(hp, ']', (size_t)(hend - hp));
        if (!cb) return;
        size_t hl = (size_t)(cb - (hp + 1));
        if (hl >= cap) hl = cap - 1;
        for (size_t i = 0; i < hl; i++) out[i] = (char)tolower((unsigned char)hp[1 + i]);
        out[hl] = '\0';
        return;
    }
    for (const char *p = hp; p < hend; p++) if (*p == ':') { hend = p; break; }
    size_t hl = (size_t)(hend - hp);
    if (hl >= cap) hl = cap - 1;
    for (size_t i = 0; i < hl; i++) out[i] = (char)tolower((unsigned char)hp[i]);
    out[hl] = '\0';
}

json_node_t *classify_responses_route(const char *provider, const char *base_url,
                                      const char *hostname_override, const char *lower_override) {
    const char *url = base_url ? base_url : "";
    char hostname[256];
    if (hostname_override && *hostname_override) {
        size_t hl = strlen(hostname_override);
        if (hl >= sizeof(hostname)) hl = sizeof(hostname) - 1;
        for (size_t i = 0; i < hl; i++) hostname[i] = (char)tolower((unsigned char)hostname_override[i]);
        hostname[hl] = '\0';
    } else {
        cra_hostname_of(url, hostname, sizeof(hostname));
    }
    char lower_buf[1024];
    const char *lower_src = (lower_override && *lower_override) ? lower_override : url;
    size_t ll = strlen(lower_src);
    if (ll >= sizeof(lower_buf)) ll = sizeof(lower_buf) - 1;
    for (size_t i = 0; i < ll; i++) lower_buf[i] = (char)tolower((unsigned char)lower_src[i]);
    lower_buf[ll] = '\0';
    int host_chatgpt = strcmp(hostname, "chatgpt.com") == 0 ||
        (strlen(hostname) > 12 && strcmp(hostname + strlen(hostname) - 12, ".chatgpt.com") == 0);
    int is_codex = (provider && strcmp(provider, "openai-codex") == 0) ||
                   (host_chatgpt && strstr(lower_buf, "/backend-api/codex") != NULL);
    int is_xai = (provider && (strcmp(provider, "xai") == 0 || strcmp(provider, "xai-oauth") == 0)) ||
                 strcmp(hostname, "api.x.ai") == 0;
    json_node_t *endpoint = json_new_object();
    json_object_set(endpoint, "replay_item_ids", json_new_bool(1));
    json_object_set(endpoint, "prompt_cache_key", json_new_bool(1));
    json_object_set(endpoint, "issuer_kind", json_new_string(""));
    json_object_set(endpoint, "native_compaction", json_new_bool(1));
    json_object_set(endpoint, "profile_reasoning", json_new_bool(0));
    json_node_t *o = json_new_object();
    json_object_set(o, "is_codex_backend", json_new_bool(is_codex ? 1 : 0));
    json_object_set(o, "is_xai_responses", json_new_bool(is_xai ? 1 : 0));
    json_object_set(o, "endpoint", endpoint);
    return o;
}

/* ── _normalize_codex_response ──────────────────────────────────────────── */
static char *cra_nm_lower_trim(const json_node_t *node) {
    if (!node || node->type != JSON_STRING) return NULL;
    char *d = cra_pf_trimdup(json_string_value(node));
    for (char *p = d; *p; p++) *p = (char)tolower((unsigned char)*p);
    return d;
}

static int cra_nm_ci_at(const char *text, const char *needle) {
    size_t nl = strlen(needle);
    for (size_t i = 0; i < nl; i++) {
        if (tolower((unsigned char)text[i]) != tolower((unsigned char)needle[i])) return 0;
    }
    return 1;
}

static int cra_nm_leadin_matches(const char *line) {
    char buf[512];
    size_t bl = strlen(line);
    if (bl >= sizeof(buf)) bl = sizeof(buf) - 1;
    for (size_t i = 0; i < bl; i++) buf[i] = (char)tolower((unsigned char)line[i]);
    buf[bl] = '\0';
    char *p = buf;
    static const char *lead_words[] = {"next", "first", "then", "okay", "ok", "alright", NULL};
    for (int i = 0; lead_words[i]; i++) {
        size_t wl = strlen(lead_words[i]);
        if (strncmp(p, lead_words[i], wl) == 0) {
            char c = p[wl];
            if (c == '\0' || (!isalnum((unsigned char)c) && c != '_')) {
                p += wl;
                while (*p == ' ' || *p == '\t' || *p == ',' || *p == '-' ||
                       (p[0] == '\xe2' && p[1] == '\x80' && (p[2] == '\x94' || p[2] == '\x93'))) {
                    if (*p == '\xe2') p += 3; else p++;
                }
                break;
            }
        }
    }
    if (strncmp(p, "sure,", 5) == 0) { p += 5; while (*p == ' ' || *p == '\t') p++; }
    if (strncmp(p, "now", 3) == 0 && (p[3] == ' ' || p[3] == '\t')) {
        p += 3;
        while (*p == ' ' || *p == '\t') p++;
    }
    static const char *intros[] = {"let me ", "i'll ", "i\xe2\x80\x99ll ", "i will ", "i'm ", "i am ", NULL};
    for (int i = 0; intros[i]; i++) {
        size_t il = strlen(intros[i]);
        if (strncmp(p, intros[i], il) == 0) { p += il; break; }
    }
    static const char *verbs[] = {"creating", "create", "writing", "write", "executing", "execute",
                                  "checking", "check", "verifying", "verify", "updating", "update",
                                  "installing", "install", "editing", "edit", "making", "make",
                                  "running", "runing", "runn", "run", NULL};
    for (int i = 0; verbs[i]; i++) {
        size_t vl = strlen(verbs[i]);
        if (strncmp(p, verbs[i], vl) == 0) {
            char c = p[vl];
            if (c == '\0' || (!isalnum((unsigned char)c) && c != '_')) return 1;
        }
    }
    return 0;
}

static const char *cra_nm_skip_ws(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static const char *cra_nm_parse_string(const char *p, char *out, size_t cap) {
    if (*p != '"') return NULL;
    p++;
    size_t w = 0;
    while (*p && *p != '"') {
        if (*p == '\\' && p[1]) p++;
        if (out && w + 1 < cap) out[w++] = *p;
        p++;
    }
    if (*p != '"') return NULL;
    if (out) out[w] = '\0';
    return p + 1;
}

static int cra_nm_leaked(const char *text) {
    if (!text || !*text) return 0;
    const char *needle = "to=functions.";
    size_t nl = strlen(needle);
    for (size_t i = 0; text[i]; i++) {
        if ((i == 0 || isspace((unsigned char)text[i-1]) || text[i-1] == '>' || text[i-1] == '|') &&
            cra_nm_ci_at(text + i, needle)) {
            char c = text[i + nl];
            if (isalpha((unsigned char)c) || c == '_') return 1;
        }
    }
    size_t tlen = strlen(text);
    for (size_t s = 0; s < tlen; s++) {
        if (text[s] != '{') continue;
        int line_start = (s == 0);
        if (!line_start) {
            size_t q = s;
            while (q > 0 && (text[q-1] == ' ' || text[q-1] == '\t')) q--;
            line_start = (q == 0 || text[q-1] == '\n');
            if (!line_start) continue;
        }
        const char *p = cra_nm_skip_ws(text + s);
        if (*p != '{') continue;
        p = cra_nm_skip_ws(p + 1);
        char keybuf[64];
        p = cra_nm_parse_string(p, keybuf, sizeof(keybuf));
        if (!p || strcmp(keybuf, "cmd") != 0) continue;
        p = cra_nm_skip_ws(p);
        if (*p != ':') continue;
        p = cra_nm_skip_ws(p + 1);
        p = cra_nm_parse_string(p, NULL, 0);
        if (!p) continue;
        int ok = 0;
        for (;;) {
            p = cra_nm_skip_ws(p);
            if (*p == '}') { p = cra_nm_skip_ws(p + 1); ok = (*p == '\0'); break; }
            if (*p != ',') break;
            p = cra_nm_skip_ws(p + 1);
            char k2[64];
            const char *ks = p;
            p = cra_nm_parse_string(p, k2, sizeof(k2));
            if (!p) break;
            if (!(isalpha((unsigned char)k2[0]) || k2[0] == '_')) break;
            int kbad = 0;
            for (size_t ki = 1; k2[ki]; ki++) if (!isalnum((unsigned char)k2[ki]) && k2[ki] != '_' && k2[ki] != '-') kbad = 1;
            if (kbad) break;
            (void)ks;
            p = cra_nm_skip_ws(p);
            if (*p != ':') break;
            p = cra_nm_skip_ws(p + 1);
            if (*p == '"') { p = cra_nm_parse_string(p, NULL, 0); if (!p) break; }
            else if (strncmp(p, "true", 4) == 0) p += 4;
            else if (strncmp(p, "false", 5) == 0) p += 5;
            else if (strncmp(p, "null", 4) == 0) p += 4;
            else {
                const char *q = p;
                if (*q == '-') q++;
                int digs = 0;
                while (isdigit((unsigned char)*q)) { q++; digs++; }
                if (!digs) break;
                if (*q == '.') { q++; int f2 = 0; while (isdigit((unsigned char)*q)) { q++; f2++; } if (!f2) break; }
                p = q;
            }
        }
        if (!ok) continue;
        size_t seg_end = s;
        while (seg_end > 0 && text[seg_end-1] != '\n') seg_end--;
        if (seg_end > 0) seg_end--;
        char *seg = strndup(text, seg_end);
        if (!seg) return 0;
        char *trimmed = cra_pf_trimdup(seg);
        free(seg);
        if (!*trimmed) { free(trimmed); return 0; }
        char *last_nl = strrchr(trimmed, '\n');
        const char *last_line = last_nl ? last_nl + 1 : trimmed;
        int r = cra_nm_leadin_matches(last_line);
        free(trimmed);
        return r;
    }
    return 0;
}

static char *cra_nm_join_trim(const json_node_t *arr, const char *sep) {
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) return strdup("");
    buf[0] = '\0';
    size_t n = json_array_count(arr);
    size_t sl = strlen(sep);
    for (size_t i = 0; i < n; i++) {
        json_node_t *el = json_get(arr, i);
        const char *s = (el && el->type == JSON_STRING) ? json_string_value(el) : NULL;
        if (!s) continue;
        size_t need = len + sl + strlen(s) + 1;
        if (need > cap) {
            size_t nc = cap;
            while (nc < need) nc *= 2;
            char *g = realloc(buf, nc);
            if (!g) break;
            buf = g; cap = nc;
        }
        if (len) { strcat(buf, sep); len += sl; }
        strcat(buf, s); len += strlen(s);
    }
    char *tr = cra_pf_trimdup(buf);
    free(buf);
    return tr;
}

json_node_t *normalize_codex_response(const json_node_t *response,
                                            const char *issuer_kind,
                                            const char *issuer_model,
                                            int recover_leaked_tool_call) {
    if (!response || response->type != JSON_OBJECT) return NULL;
    char *response_status = cra_nm_lower_trim(json_object_get(response, "status"));
    char *incomplete_reason = NULL;
    {
        json_node_t *inc = json_object_get(response, "incomplete_details");
        json_node_t *rnode = inc ? json_object_get(inc, "reason") : NULL;
        char *rs = cra_pf_pystr(rnode);
        incomplete_reason = cra_pf_trimdup(rs ? rs : "");
        free(rs);
        for (char *p = incomplete_reason; *p; p++) *p = (char)tolower((unsigned char)*p);
    }
    int response_incomplete_content_filter = response_status && strcmp(response_status, "incomplete") == 0 &&
                                             strcmp(incomplete_reason, "content_filter") == 0;
    json_node_t *output = json_object_get(response, "output");
    json_node_t *synth_output = NULL;
    if (!output || output->type != JSON_ARRAY || json_array_count(output) == 0) {
        json_node_t *otnode = json_object_get(response, "output_text");
        const char *ot = (otnode && otnode->type == JSON_STRING) ? json_string_value(otnode) : NULL;
        int ot_nonblank = 0;
        if (ot) { char *t = cra_pf_trimdup(ot); ot_nonblank = *t; free(t); }
        synth_output = json_new_array();
        json_node_t *msg = json_new_object();
        json_object_set(msg, "type", json_new_string("message"));
        json_object_set(msg, "role", json_new_string("assistant"));
        json_object_set(msg, "status", json_new_string("completed"));
        json_node_t *carr = json_new_array();
        if (!ot_nonblank && !response_incomplete_content_filter) {
            json_free(carr); json_free(msg); json_free(synth_output);
            free(response_status); free(incomplete_reason);
            return NULL;
        }
        if (ot_nonblank) {
            json_node_t *po = json_new_object();
            json_object_set(po, "type", json_new_string("output_text"));
            json_object_set(po, "text", json_new_string(ot));
            json_array_append(carr, po);
        }
        json_object_set(msg, "content", carr);
        json_array_append(synth_output, msg);
        output = synth_output;
    }
    if (response_status && (strcmp(response_status, "failed") == 0 || strcmp(response_status, "cancelled") == 0)) {
        if (synth_output) json_free(synth_output);
        free(response_status); free(incomplete_reason);
        return NULL;
    }
    json_node_t *content_parts = json_new_array();
    json_node_t *reasoning_parts = json_new_array();
    json_node_t *reasoning_items_raw = json_new_array();
    json_node_t *message_items_raw = json_new_array();
    json_node_t *tool_calls = json_new_array();
    int has_incomplete = response_status && (strcmp(response_status, "queued") == 0 || strcmp(response_status, "in_progress") == 0 || strcmp(response_status, "incomplete") == 0);
    int saw_streaming = response_status && (strcmp(response_status, "queued") == 0 || strcmp(response_status, "in_progress") == 0);
    int saw_commentary = 0, saw_final = 0, saw_reasoning = 0;
    static const char *SERVER_SIDE[] = {"web_search_call","file_search_call","code_interpreter_call","image_generation_call","computer_call","local_shell_call","mcp_call",NULL};
    size_t on = json_array_count(output);
    for (size_t idx = 0; idx < on; idx++) {
        json_node_t *item = json_get(output, idx);
        if (!item || item->type != JSON_OBJECT) continue;
        const char *it = json_get_str(item, "type", NULL);
        if (!it) continue;
        char *istatus = cra_nm_lower_trim(json_object_get(item, "status"));
        int ist_incomplete = istatus && (strcmp(istatus, "queued") == 0 || strcmp(istatus, "in_progress") == 0 || strcmp(istatus, "incomplete") == 0);
        int server_side = 0;
        for (int s = 0; SERVER_SIDE[s]; s++) if (strcmp(it, SERVER_SIDE[s]) == 0) { server_side = 1; break; }
        if (ist_incomplete && !server_side) { has_incomplete = 1; saw_streaming = 1; }
        if (strcmp(it, "message") == 0) {
            char *phase = cra_nm_lower_trim(json_object_get(item, "phase"));
            int is_commentary = phase && (strcmp(phase, "commentary") == 0 || strcmp(phase, "analysis") == 0);
            if (is_commentary) saw_commentary = 1;
            if (phase && (strcmp(phase, "final_answer") == 0 || strcmp(phase, "final") == 0)) saw_final = 1;
            json_node_t *parts = json_new_array();
            int any_text = 0;
            json_node_t *content_node = json_object_get(item, "content");
            if (content_node && content_node->type == JSON_ARRAY) {
                size_t cn = json_array_count(content_node);
                for (size_t k = 0; k < cn; k++) {
                    json_node_t *part = json_get(content_node, k);
                    if (!part || part->type != JSON_OBJECT) continue;
                    const char *pt = json_get_str(part, "type", NULL);
                    json_node_t *tnode = NULL;
                    if (pt && strcmp(pt, "refusal") == 0) tnode = json_object_get(part, "refusal");
                    else if (pt && (strcmp(pt, "output_text") == 0 || strcmp(pt, "text") == 0)) tnode = json_object_get(part, "text");
                    if (!tnode || tnode->type != JSON_STRING) continue;
                    const char *tv = json_string_value(tnode);
                    if (tv && *tv) any_text = 1;
                    json_node_t *po = json_new_object();
                    json_object_set(po, "type", json_new_string("output_text"));
                    json_object_set(po, "text", json_new_string(tv ? tv : ""));
                    json_array_append(parts, po);
                }
            }
            if (any_text) {
                size_t cap = 4096, len = 0;
                char *joined = malloc(cap);
                if (joined) {
                    joined[0] = '\0';
                    size_t pn = json_array_count(parts);
                    for (size_t k = 0; k < pn; k++) {
                        json_node_t *po = json_get(parts, k);
                        const char *tv = po ? json_get_str(po, "text", "") : "";
                        size_t need = len + strlen(tv) + 1;
                        if (need > cap) { size_t nc = cap; while (nc < need) nc *= 2; char *g = realloc(joined, nc); if (!g) break; joined = g; cap = nc; }
                        strcat(joined, tv); len += strlen(tv);
                    }
                    char *stripped = cra_pf_trimdup(joined);
                    free(joined);
                    if (*stripped) json_array_append(is_commentary ? reasoning_parts : content_parts, json_new_string(stripped));
                    free(stripped);
                }
                json_node_t *raw = json_new_object();
                json_object_set(raw, "type", json_new_string("message"));
                json_object_set(raw, "role", json_new_string("assistant"));
                char *st = normalize_responses_message_status(json_object_get(item, "status"), "completed");
                json_object_set(raw, "status", json_new_string(st ? st : "completed"));
                free(st);
                json_object_set(raw, "content", parts);
                parts = NULL;
                const char *iid = json_get_str(item, "id", NULL);
                if (iid && *iid) json_object_set(raw, "id", json_new_string(iid));
                if (phase && *phase) json_object_set(raw, "phase", json_new_string(phase));
                json_object_set(raw, "_codex_output_index", json_new_number((double)idx));
                json_array_append(message_items_raw, raw);
            }
            if (parts) json_free(parts);
            free(phase);
        } else if (strcmp(it, "reasoning") == 0 || strcmp(it, "compaction") == 0) {
            int is_reasoning = strcmp(it, "reasoning") == 0;
            if (is_reasoning) {
                saw_reasoning = 1;
                char *rt = extract_responses_reasoning_text(item);
                if (rt && *rt) json_array_append(reasoning_parts, json_new_string(rt));
                free(rt);
            }
            json_node_t *enc_node = json_object_get(item, "encrypted_content");
            const char *enc = (enc_node && enc_node->type == JSON_STRING) ? json_string_value(enc_node) : NULL;
            if (enc && *enc) {
                const char *iid = json_get_str(item, "id", NULL);
                int rs_tmp = is_reasoning && iid && strncmp(iid, "rs_tmp_", 7) == 0;
                if (!rs_tmp) {
                    json_node_t *raw = json_new_object();
                    json_object_set(raw, "type", json_new_string(it));
                    json_object_set(raw, "encrypted_content", json_new_string(enc));
                    if (issuer_kind) json_object_set(raw, "_issuer_kind", json_new_string(issuer_kind));
                    if (issuer_model) json_object_set(raw, "_issuer_model", json_new_string(issuer_model));
                    if (is_reasoning) {
                        if (iid && *iid) json_object_set(raw, "id", json_new_string(iid));
                        json_node_t *summary = json_object_get(item, "summary");
                        if (summary && summary->type == JSON_ARRAY) {
                            json_node_t *rs2 = json_new_array();
                            size_t sn = json_array_count(summary);
                            for (size_t k = 0; k < sn; k++) {
                                json_node_t *sp = json_get(summary, k);
                                if (!sp || sp->type != JSON_OBJECT) continue;
                                json_node_t *stnode = json_object_get(sp, "text");
                                if (!stnode || stnode->type != JSON_STRING) continue;
                                json_node_t *so = json_new_object();
                                json_object_set(so, "type", json_new_string("summary_text"));
                                json_object_set(so, "text", json_new_string(json_string_value(stnode)));
                                json_array_append(rs2, so);
                            }
                            json_object_set(raw, "summary", rs2);
                        }
                    }
                    json_object_set(raw, "_codex_output_index", json_new_number((double)idx));
                    json_array_append(reasoning_items_raw, raw);
                }
            }
        } else if (strcmp(it, "custom_tool_call") == 0 || (strcmp(it, "function_call") == 0 && !ist_incomplete)) {
            const char *fn_name = json_get_str(item, "name", "");
            if (!fn_name) fn_name = "";
            json_node_t *anode = json_object_get(item, strcmp(it, "function_call") == 0 ? "arguments" : "input");
            char *arguments = NULL;
            if (!anode) arguments = strdup("{}");
            else if (anode->type == JSON_STRING) { const char *s = json_string_value(anode); arguments = strdup(s ? s : ""); }
            else if (anode->type == JSON_OBJECT || anode->type == JSON_ARRAY) arguments = json_dumps_default(anode);
            else arguments = json_serialize(anode);
            const char *raw_item_id = json_get_str(item, "id", NULL);
            const char *raw_call_id = json_get_str(item, "call_id", NULL);
            char *emb_call = NULL, *emb_resp = NULL;
            split_responses_tool_id(raw_item_id, &emb_call, &emb_resp);
            char *call_id = NULL;
            if (cra_pf_nonblank(raw_call_id)) call_id = cra_pf_trimdup(raw_call_id);
            else if (cra_pf_nonblank(emb_call)) call_id = cra_pf_trimdup(emb_call);
            else {
                free(call_id);
                call_id = deterministic_call_id(fn_name, arguments, (int)json_array_count(tool_calls));
            }
            free(emb_call); free(emb_resp);
            char *fc_id = derive_responses_function_call_id(call_id, raw_item_id);
            json_node_t *tc = json_new_object();
            json_object_set(tc, "id", json_new_string(call_id));
            json_object_set(tc, "call_id", json_new_string(call_id));
            json_object_set(tc, "response_item_id", json_new_string(fc_id ? fc_id : ""));
            json_object_set(tc, "type", json_new_string("function"));
            json_node_t *fn = json_new_object();
            json_object_set(fn, "name", json_new_string(fn_name));
            json_object_set(fn, "arguments", json_new_string(arguments ? arguments : "{}"));
            json_object_set(tc, "function", fn);
            json_object_set(tc, "_codex_output_index", json_new_number((double)idx));
            free(call_id); free(fc_id); free(arguments);
            json_array_append(tool_calls, tc);
        }
        free(istatus);
    }
    if (synth_output) json_free(synth_output);
    char *final_text = cra_nm_join_trim(content_parts, "\n");
    if (!*final_text && (saw_final || !saw_commentary)) {
        json_node_t *otnode = json_object_get(response, "output_text");
        if (otnode && otnode->type == JSON_STRING) {
            char *tr = cra_pf_trimdup(json_string_value(otnode));
            free(final_text);
            final_text = tr;
        }
    }
    int has_tools = json_array_count(tool_calls) > 0;
    int leaked = 0;
    leaked = recover_leaked_tool_call && *final_text && !has_tools && cra_nm_leaked(final_text);
    if (leaked) { free(final_text); final_text = strdup(""); }
    if (issuer_kind && strcmp(issuer_kind, "xai_responses") == 0 && !*final_text && !has_tools &&
        json_array_count(reasoning_parts) > 0) {
        char *joined = cra_nm_join_trim(reasoning_parts, "\n\n");
        char *marker = strstr(joined, "<response>");
        if (marker) {
            char *tail = marker + strlen("<response>");
            char *endm = strstr(tail, "</response>");
            char *salv_raw = endm ? strndup(tail, (size_t)(endm - tail)) : strdup(tail);
            char *salvaged = cra_pf_trimdup(salv_raw);
            free(salv_raw);
            if (*salvaged) {
                free(final_text);
                final_text = salvaged;
                char *prefix_raw = strndup(joined, (size_t)(marker - joined));
                char *prefix = cra_pf_trimdup(prefix_raw);
                free(prefix_raw);
                json_free(reasoning_parts);
                reasoning_parts = json_new_array();
                if (*prefix) json_array_append(reasoning_parts, json_new_string(prefix));
                free(prefix);
            } else free(salvaged);
        }
        free(joined);
    }
    char *reasoning_str = json_array_count(reasoning_parts) > 0 ? cra_nm_join_trim(reasoning_parts, "\n\n") : strdup("");
    int reasoning_only = (json_array_count(reasoning_items_raw) > 0 || json_array_count(reasoning_parts) > 0 || saw_reasoning) && !*final_text;
    int trusted_final = response_status && strcmp(response_status, "completed") == 0 &&
                        !(issuer_kind && (strcmp(issuer_kind, "codex_backend") == 0 || strcmp(issuer_kind, "xai_responses") == 0));
    const char *finish_reason;
    if (has_tools) finish_reason = "tool_calls";
    else if (response_incomplete_content_filter) finish_reason = "content_filter";
    else if (leaked || saw_streaming || ((has_incomplete || saw_commentary) && !saw_final) ||
             (reasoning_only && !trusted_final)) finish_reason = "incomplete";
    else finish_reason = "stop";
    json_node_t *result = json_new_object();
    json_object_set(result, "content", json_new_string(final_text));
    json_object_set(result, "reasoning", json_new_string(reasoning_str));
    json_object_set(result, "tool_calls", tool_calls);
    json_object_set(result, "codex_reasoning_items", reasoning_items_raw);
    if (leaked) { json_free(message_items_raw); message_items_raw = json_new_array(); }
    json_object_set(result, "codex_message_items", message_items_raw);
    json_object_set(result, "finish_reason", json_new_string(finish_reason));
    free(final_text); free(reasoning_str);
    free(response_status); free(incomplete_reason);
    json_free(content_parts);
    json_free(reasoning_parts);
    return result;
}

/* PoP: agent_codex_responses_u_format_responses_error
 * @ agent/codex_responses_adapter.py:_format_responses_error */
/* "<code>: <message>" else whichever, else status default. Input JSON
 * {"error":..., "status":...}. field() strips whitespace and treats non-string
 * truthy values as str(value). */
static int _cre_truthy(json_t *v){ if(!v) return 0;
    if(v->type==JSON_BOOL) return v->bool_val;
    if(v->type==JSON_NUMBER) return v->num_val!=0.0;
    if(v->type==JSON_STRING) return v->str_val&&v->str_val[0];
    if(v->type==JSON_ARRAY) return v->c.count>0;
    if(v->type==JSON_OBJECT) return v->c.count>0;
    return 0; }
static void _cre_strip(char *s){ char *q=s; while(*q==' '||*q=='\t'||*q=='\n'||*q=='\r'||*q=='\v'||*q=='\f') q++;
    if(q!=s) memmove(s,q,strlen(q)+1);
    size_t n=strlen(s); while(n>0){char c=s[n-1]; if(c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f') s[--n]='\0'; else break;} }
static char *_cre_field(json_t *err, const char *name){
    if(!err||!json_is_object(err)) return strdup("");
    json_t *v=json_obj_get(err,name);
    if(!v) return strdup("");
    char buf[512];
    if(v->type==JSON_STRING){ snprintf(buf,sizeof buf,"%s",v->str_val?v->str_val:""); }
    else if(v->type==JSON_BOOL){ snprintf(buf,sizeof buf,"%s",v->bool_val?"True":"False"); }
    else if(v->type==JSON_NUMBER){ double d=v->num_val; if(d==(double)(long long)d&&fabs(d)<1e15) snprintf(buf,sizeof buf,"%lld",(long long)d); else snprintf(buf,sizeof buf,"%g",d); }
    else if(_cre_truthy(v)){ snprintf(buf,sizeof buf,"%s",v->type==JSON_ARRAY?"[]":"{}"); }
    else return strdup("");
    _cre_strip(buf); return strdup(buf);
}
char *agent_codex_responses_u_format_responses_error(const char *arg){
    json_t *o = arg ? json_parse(arg,NULL) : NULL;
    json_t *err = (o&&json_is_object(o)) ? json_obj_get(o,"error") : NULL;
    const char *status = "";
    if(o&&json_is_object(o)){ json_t*st=json_obj_get(o,"status"); if(st&&json_is_string(st)&&st->str_val) status=st->str_val; }
    char *code=_cre_field(err,"code"), *msg=_cre_field(err,"message");
    char *out = NULL;
    if(*code && *msg){ size_t n=strlen(code)+strlen(msg)+3; out=malloc(n); if(!out) goto cre_fail; snprintf(out,n,"%s: %s",code,msg); }
    else if(*msg) out=strdup(msg);
    else if(*code) out=strdup(code);
    else if(_cre_truthy(err)){ out=malloc(600); if(!out) goto cre_fail; snprintf(out,600,"%s", arg?arg:""); }
    else { size_t n=strlen(status)+40; out=malloc(n); if(!out) goto cre_fail; snprintf(out,n,"Responses API returned status '%s'",status); }
    free(code); free(msg); if(o) json_free(o); return out;
cre_fail:                       /* OOM: release the parsed doc and the borrowed field copies */
    free(code); free(msg); if(o) json_free(o); return NULL;
}

/* PoP: agent_codex_responses_adapter_u_derive_responses_function_call_id
 * @ agent/codex_responses_adapter.py:_derive_responses_function_call_id */
/* JSON wrapper over derive_responses_function_call_id() for the gate. */
char *agent_codex_responses_adapter_u_derive_responses_function_call_id(const char *arg) {
    json_t *o = arg ? json_parse(arg, NULL) : NULL;
    const char *c = NULL, *r = NULL;
    if (o && json_is_object(o)) {
        json_t *cv = json_obj_get(o, "call_id"), *rv = json_obj_get(o, "response_item_id");
        if (cv && json_is_string(cv)) c = cv->str_val;
        if (rv && json_is_string(rv)) r = rv->str_val;
    }
    char *out = derive_responses_function_call_id(c, r);
    if (o) json_free(o);
    return out ? out : strdup("");
}
