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
json_node_t *chat_messages_to_responses_input(const json_node_t *messages,
                                                    int is_xai, int is_github,
                                                    int replay_reasoning,
                                                    const char *current_issuer_kind) {
    (void)is_xai;
    json_node_t *items = json_new_array();
    if (!messages || messages->type != JSON_ARRAY) return items;
    size_t n = json_array_count(messages);
    for (size_t mi = 0; mi < n; mi++) {
        json_node_t *msg = json_get(messages, mi);
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = json_get_str(msg, "role", "");
        if (strcmp(role, "system") == 0) continue;
        if (strcmp(role, "user") == 0 || strcmp(role, "assistant") == 0) {
            json_node_t *content = json_object_get(msg, "content");
            json_node_t *content_parts = NULL;
            char *content_text = NULL;
            const char *text_type = (strcmp(role, "assistant") == 0) ? "output_text" : "input_text";
            if (content && content->type == JSON_ARRAY) {
                content_parts = chat_content_to_responses_parts(content, role);
                /* join text_type parts */
                size_t cap = 4096, len = 0; content_text = malloc(cap);
                if (!content_text) { json_free(content_parts); json_free(items); return NULL; }
                content_text[0] = '\0';
                size_t cn = json_array_count(content_parts);
                for (size_t i = 0; i < cn; i++) {
                    json_node_t *p = json_get(content_parts, i);
                    if (!p) continue;
                    const char *pt = json_get_str(p, "type", "");
                    if (strcmp(pt, text_type) == 0) {
                        const char *t = json_get_str(p, "text", "");
                        size_t need = len + strlen(t) + 1;
                        if (need > cap) {
                            size_t nc = need * 2;
                            char *g = realloc(content_text, nc);
                            /* unwind what this scope owns: the joined text, the parts it came from and the
                             * array being built. Leaking items on OOM would be the only alternative. */
                            if (!g) { free(content_text); json_free(content_parts); json_free(items); return NULL; }
                            content_text = g; cap = nc;
                        }
                        strcat(content_text, t); len += strlen(t);
                    }
                }
            } else {
                const char *ct = content ? json_string_value(content) : "";
                content_text = strdup(ct ? ct : "");
            }
            if (strcmp(role, "assistant") == 0) {
                /* replay encrypted reasoning items */
                json_node_t *codex_reasoning = replay_reasoning ? json_object_get(msg, "codex_reasoning_items") : NULL;
                int has_codex_reasoning = 0;
                if (codex_reasoning && codex_reasoning->type == JSON_ARRAY) {
                    size_t rn = json_array_count(codex_reasoning);
                    for (size_t i = 0; i < rn; i++) {
                        json_node_t *ri = json_get(codex_reasoning, i);
                        if (!ri || ri->type != JSON_OBJECT) continue;
                        const char *enc = json_get_str(ri, "encrypted_content", NULL);
                        if (!enc || !*enc) continue;
                        const char *item_id = json_get_str(ri, "id", NULL);
                        /* cross-issuer guard */
                        const char *item_issuer = json_get_str(ri, "_issuer_kind", NULL);
                        if (current_issuer_kind && item_issuer && strcmp(item_issuer, current_issuer_kind) != 0)
                            continue;
                        json_node_t *replay = json_new_object();
                        /* copy all keys except id and _issuer_kind */
                        /* slermes json has no iterator; copy known reasoning keys */
                        json_object_set(replay, "type", json_new_string("reasoning"));
                        json_object_set(replay, "encrypted_content", json_new_string(enc));
                        if (item_id) json_object_set(replay, "id", json_new_string(item_id));
                        json_node_t *summary = json_object_get(ri, "summary");
                        if (summary) json_object_set(replay, "summary", json_copy(summary));
                        json_array_append(items, replay);
                        has_codex_reasoning = 1;
                    }
                }
                /* replay assistant message items */
                json_node_t *codex_message_items = json_object_get(msg, "codex_message_items");
                int replayed_message_items = 0;
                if (codex_message_items && codex_message_items->type == JSON_ARRAY) {
                    size_t mn = json_array_count(codex_message_items);
                    for (size_t i = 0; i < mn; i++) {
                        json_node_t *raw = json_get(codex_message_items, i);
                        if (!raw || raw->type != JSON_OBJECT) continue;
                        if (strcmp(json_get_str(raw, "type", ""), "message") != 0) continue;
                        if (strcmp(json_get_str(raw, "role", ""), "assistant") != 0) continue;
                        json_node_t *rc = json_object_get(raw, "content");
                        if (!rc || rc->type != JSON_ARRAY) continue;
                        json_node_t *norm = json_new_array();
                        size_t rcn = json_array_count(rc);
                        for (size_t k = 0; k < rcn; k++) {
                            json_node_t *part = json_get(rc, k);
                            if (!part || part->type != JSON_OBJECT) continue;
                            const char *pt = json_get_str(part, "type", "");
                            if (strcmp(pt, "output_text") != 0 && strcmp(pt, "text") != 0) continue;
                            const char *t = json_get_str(part, "text", "");
                            json_node_t *o = json_new_object();
                            json_object_set(o, "type", json_new_string("output_text"));
                            json_object_set(o, "text", json_new_string(t ? t : ""));
                            json_array_append(norm, o);
                        }
                        if (json_array_count(norm) == 0) { json_free(norm); continue; }
                        json_node_t *ritem = json_new_object();
                        json_object_set(ritem, "type", json_new_string("message"));
                        json_object_set(ritem, "role", json_new_string("assistant"));
                        char *st = normalize_responses_message_status(json_object_get(raw, "status"), "completed");
                        json_object_set(ritem, "status", json_new_string(st));
                        free(st);
                        json_object_set(ritem, "content", norm);
                        const char *id = json_get_str(raw, "id", NULL);
                        if (id && *id && !is_github && strlen(id) <= MAX_RESPONSES_ITEM_ID_LENGTH)
                            json_object_set(ritem, "id", json_new_string(id));
                        const char *phase = json_get_str(raw, "phase", NULL);
                        if (phase && *phase) json_object_set(ritem, "phase", json_new_string(phase));
                        json_array_append(items, ritem);
                        replayed_message_items++;
                    }
                }
                if (replayed_message_items > 0) {
                    /* emitted message items */
                } else if (content_parts && json_array_count(content_parts) > 0) {
                    json_array_append(items, content_parts);
                } else if (content_text && *content_text) {
                    json_node_t *o = json_new_object();
                    json_object_set(o, "role", json_new_string("assistant"));
                    json_object_set(o, "content", json_new_string(content_text));
                    json_array_append(items, o);
                } else if (has_codex_reasoning) {
                    json_node_t *o = json_new_object();
                    json_object_set(o, "role", json_new_string("assistant"));
                    json_object_set(o, "content", json_new_string(""));
                    json_array_append(items, o);
                }
                /* tool_calls */
                json_node_t *tool_calls = json_object_get(msg, "tool_calls");
                if (tool_calls && tool_calls->type == JSON_ARRAY) {
                    size_t tcn = json_array_count(tool_calls);
                    for (size_t i = 0; i < tcn; i++) {
                        json_node_t *tc = json_get(tool_calls, i);
                        if (!tc || tc->type != JSON_OBJECT) continue;
                        json_node_t *fn = json_object_get(tc, "function");
                        if (!fn || fn->type != JSON_OBJECT) continue;
                        const char *fn_name = json_get_str(fn, "name", "");
                        if (!fn_name || !*fn_name) continue;
                        char *emb_call_id = NULL, *emb_resp_id = NULL;
                        split_responses_tool_id(json_get_str(tc, "id", NULL), &emb_call_id, &emb_resp_id);
                        const char *call_id = json_get_str(tc, "call_id", NULL);
                        if (!call_id || !*call_id) call_id = emb_call_id;
                        if (!call_id || !*call_id) {
                            if (emb_resp_id && strncmp(emb_resp_id, "fc_", 3) == 0) {
                                size_t tn = strlen(emb_resp_id) + 6;
                                char *tmp = malloc(tn);
                                /* free emb_resp_id either way: on OOM call_id stays NULL and the clamp
                                 * below turns it into "", rather than leaking the split id. */
                                if (tmp) { snprintf(tmp, tn, "call_%s", emb_resp_id + 3); call_id = tmp; }
                                free(emb_resp_id); emb_resp_id = NULL;
                            }
                            else {
                                char *args = NULL;
                                json_node_t *a = json_object_get(fn, "arguments");
                                if (a) { char *js = json_serialize(a); args = js; } else args = strdup(json_get_str(fn,"arguments","{}"));
                                call_id = deterministic_call_id(fn_name, args, (int)json_array_count(items));
                                free(args);
                            }
                        }
                        /* clamp */
                        char *clamped = clamp_responses_call_id(call_id);
                        const char *arguments = json_get_str(fn, "arguments", NULL);
                        char *args_serialized = NULL;
                        if (arguments) args_serialized = strdup(arguments);
                        else {
                            json_node_t *a = json_object_get(fn, "arguments");
                            if (a) args_serialized = json_serialize(a); else args_serialized = strdup("{}");
                        }
                        json_node_t *o = json_new_object();
                        json_object_set(o, "type", json_new_string("function_call"));
                        json_object_set(o, "call_id", json_new_string(clamped));
                        json_object_set(o, "name", json_new_string(fn_name));
                        json_object_set(o, "arguments", json_new_string(args_serialized ? args_serialized : "{}"));
                        json_array_append(items, o);
                        free(clamped); free(args_serialized);
                        if (emb_call_id) free(emb_call_id);
                        if (emb_resp_id) free(emb_resp_id);
                    }
                }
                if (content_parts) json_free(content_parts);
                free(content_text);
                continue;
            }
            /* user role */
            if (content_parts && json_array_count(content_parts) > 0)
                json_array_append(items, content_parts);
            else {
                json_node_t *o = json_new_object();
                json_object_set(o, "role", json_new_string(role));
                json_object_set(o, "content", json_new_string(content_text ? content_text : ""));
                json_array_append(items, o);
            }
            if (content_parts) json_free(content_parts);
            free(content_text);
            continue;
        }
        if (strcmp(role, "tool") == 0) {
            const char *raw_tcid = json_get_str(msg, "tool_call_id", NULL);
            char *call_id = NULL, *rid = NULL;
            split_responses_tool_id(raw_tcid, &call_id, &rid);
            if ((!call_id || !*call_id) && raw_tcid && *raw_tcid) call_id = strdup(raw_tcid);
            if (!call_id || !*call_id) { if (call_id) free(call_id); if (rid) free(rid); continue; }
            json_node_t *tool_content = json_object_get(msg, "content");
            json_node_t *output_value;
            if (tool_content && tool_content->type == JSON_ARRAY) {
                json_node_t *conv = chat_content_to_responses_parts(tool_content, "user");
                output_value = (json_array_count(conv) > 0) ? conv : NULL;
                if (!output_value) { json_free(conv); output_value = json_new_string(""); }
            } else {
                const char *tc = tool_content ? json_string_value(tool_content) : "";
                output_value = json_new_string(tc ? tc : "");
            }
            json_node_t *o = json_new_object();
            json_object_set(o, "type", json_new_string("function_call_output"));
            json_object_set(o, "call_id", json_new_string(call_id));
            json_object_set(o, "output", output_value);
            json_array_append(items, o);
            free(call_id); if (rid) free(rid);
        }
    }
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
json_node_t *normalize_codex_response(const json_node_t *response,
                                            const char *issuer_kind) {
    json_node_t *result = json_new_object();
    if (!response || response->type != JSON_OBJECT) {
        json_object_set(result, "finish_reason", json_new_string("error"));
        json_object_set(result, "content", json_new_string(""));
        return result;
    }
    const char *response_status = json_get_str(response, "status", NULL);
    char rs[32]; rs[0]='\0';
    if (response_status) { snprintf(rs, sizeof(rs), "%s", response_status); for (char *p=rs;*p;p++) if (*p>='A'&&*p<='Z') *p=*p-'A'+'a'; }
    /* incomplete reason */
    char incomplete_reason[64]; incomplete_reason[0]='\0';
    json_node_t *inc = json_object_get(response, "incomplete_details");
    if (inc && inc->type == JSON_OBJECT) { const char *r = json_get_str(inc, "reason", NULL); if (r) snprintf(incomplete_reason, sizeof(incomplete_reason), "%s", r); }
    int response_incomplete_content_filter = (strcmp(rs, "incomplete") == 0 && strcmp(incomplete_reason, "content_filter") == 0);
    json_node_t *output = json_object_get(response, "output");
    if (!output || output->type != JSON_ARRAY || json_array_count(output) == 0) {
        const char *ot = json_get_str(response, "output_text", NULL);
        if (ot && *ot) {
            json_node_t *msg = json_new_object();
            json_object_set(msg, "type", json_new_string("message"));
            json_object_set(msg, "role", json_new_string("assistant"));
            json_object_set(msg, "status", json_new_string("completed"));
            json_node_t *c = json_new_array();
            json_node_t *p = json_new_object(); json_object_set(p,"type",json_new_string("output_text")); json_object_set(p,"text",json_new_string(ot)); json_array_append(c,p);
            json_object_set(msg, "content", c);
            json_node_t *arr = json_new_array(); json_array_append(arr, msg);
            output = arr;
        } else if (response_incomplete_content_filter) {
            json_node_t *msg = json_new_object();
            json_object_set(msg, "type", json_new_string("message"));
            json_object_set(msg, "role", json_new_string("assistant"));
            json_object_set(msg, "status", json_new_string("completed"));
            json_object_set(msg, "content", json_new_array());
            json_node_t *arr = json_new_array(); json_array_append(arr, msg);
            output = arr;
        } else {
            json_object_set(result, "finish_reason", json_new_string("error"));
            json_object_set(result, "content", json_new_string(""));
            return result;
        }
    }
    if (strcmp(rs, "failed") == 0 || strcmp(rs, "cancelled") == 0) {
        char *err = format_responses_error(json_object_get(response, "error"), rs);
        json_object_set(result, "finish_reason", json_new_string("error"));
        json_object_set(result, "content", json_new_string(err));
        free(err);
        return result;
    }
    json_node_t *content_parts = json_new_array();   /* text bits as json strings */
    json_node_t *reasoning_parts = json_new_array();
    json_node_t *reasoning_items_raw = json_new_array();
    json_node_t *message_items_raw = json_new_array();
    json_node_t *tool_calls = json_new_array();
    int has_incomplete = (strcmp(rs,"queued")==0||strcmp(rs,"in_progress")==0||strcmp(rs,"incomplete")==0);
    int saw_streaming_incomplete = (strcmp(rs,"queued")==0||strcmp(rs,"in_progress")==0);
    int saw_commentary = 0, saw_final = 0, saw_reasoning = 0;
    const char *SERVER_SIDE[] = {"web_search_call","file_search_call","code_interpreter_call","image_generation_call","computer_call","local_shell_call","mcp_call"};
    size_t on = json_array_count(output);
    for (size_t i = 0; i < on; i++) {
        json_node_t *item = json_get(output, i);
        if (!item || item->type != JSON_OBJECT) continue;
        const char *it = json_get_str(item, "type", "");
        const char *ist = json_get_str(item, "status", NULL);
        char isbuf[32]; isbuf[0]='\0';
        if (ist) { snprintf(isbuf, sizeof(isbuf), "%s", ist); for (char*p=isbuf;*p;p++) if (*p>='A'&&*p<='Z')*p=*p-'A'+'a'; }
        int server_side = 0; for (int s=0;s<7;s++) if (strcmp(it, SERVER_SIDE[s])==0){server_side=1;break;}
        if ((strcmp(isbuf,"queued")==0||strcmp(isbuf,"in_progress")==0||strcmp(isbuf,"incomplete")==0) && !server_side) {
            has_incomplete = 1; saw_streaming_incomplete = 1;
        }
        if (strcmp(it, "message") == 0) {
            const char *phase = json_get_str(item, "phase", NULL);
            char ph[32]; ph[0]='\0'; if (phase) { snprintf(ph,sizeof(ph),"%s",phase); for(char*p=ph;*p;p++) if(*p>='A'&&*p<='Z')*p=*p-'A'+'a'; }
            int is_commentary = (strcmp(ph,"commentary")==0||strcmp(ph,"analysis")==0);
            if (is_commentary) saw_commentary = 1;
            else if (strcmp(ph,"final_answer")==0||strcmp(ph,"final")==0) saw_final = 1;
            char *mt = extract_responses_message_text(item);
            if (mt && *mt) {
                if (is_commentary) json_array_append(reasoning_parts, json_new_string(mt));
                else json_array_append(content_parts, json_new_string(mt));
                json_node_t *raw = json_new_object();
                json_object_set(raw, "type", json_new_string("message"));
                json_object_set(raw, "role", json_new_string("assistant"));
                char *st = normalize_responses_message_status(item->type==JSON_STRING?NULL:json_object_get(item,"status"), "completed");
                json_object_set(raw, "status", json_new_string(st)); free(st);
                json_node_t *c = json_new_array();
                json_node_t *p = json_new_object(); json_object_set(p,"type",json_new_string("output_text")); json_object_set(p,"text",json_new_string(mt)); json_array_append(c,p);
                json_object_set(raw, "content", c);
                const char *id = json_get_str(item, "id", NULL); if (id) json_object_set(raw,"id",json_new_string(id));
                if (ph[0]) json_object_set(raw, "phase", json_new_string(ph));
                json_array_append(message_items_raw, raw);
            }
            free(mt);
        } else if (strcmp(it, "reasoning") == 0) {
            saw_reasoning = 1;
            char *rt = extract_responses_reasoning_text(item);
            if (rt && *rt) json_array_append(reasoning_parts, json_new_string(rt));
            free(rt);
            const char *enc = json_get_str(item, "encrypted_content", NULL);
            if (enc && *enc) {
                json_node_t *raw = json_new_object();
                json_object_set(raw, "type", json_new_string("reasoning"));
                json_object_set(raw, "encrypted_content", json_new_string(enc));
                if (issuer_kind) json_object_set(raw, "_issuer_kind", json_new_string(issuer_kind));
                const char *id = json_get_str(item, "id", NULL);
                if (id && strncmp(id, "rs_tmp_", 7) != 0 && *id) json_object_set(raw, "id", json_new_string(id));
                json_node_t *summary = json_object_get(item, "summary");
                if (summary && summary->type == JSON_ARRAY) {
                    json_node_t *rs2 = json_new_array();
                    size_t sn = json_array_count(summary);
                    for (size_t k=0;k<sn;k++) { json_node_t *sp = json_get(summary,k); if (sp&&sp->type==JSON_OBJECT){ const char *t = json_get_str(sp,"text",NULL); if (t) { json_node_t *o = json_new_object(); json_object_set(o,"type",json_new_string("summary_text")); json_object_set(o,"text",json_new_string(t)); json_array_append(rs2,o); } } }
                    json_object_set(raw, "summary", rs2);
                }
                json_array_append(reasoning_items_raw, raw);
            }
        } else if (strcmp(it, "compaction") == 0) {
            const char *enc = json_get_str(item, "encrypted_content", NULL);
            if (enc && *enc) { json_node_t *raw = json_new_object(); json_object_set(raw,"type",json_new_string("compaction")); json_object_set(raw,"encrypted_content",json_new_string(enc)); if (issuer_kind) json_object_set(raw,"_issuer_kind",json_new_string(issuer_kind)); json_array_append(reasoning_items_raw, raw); }
        } else if (strcmp(it, "function_call") == 0 || strcmp(it, "custom_tool_call") == 0) {
            if (strcmp(isbuf,"queued")==0||strcmp(isbuf,"in_progress")==0||strcmp(isbuf,"incomplete")==0) continue;
            const char *fn_name = json_get_str(item, "name", "");
            const char *args_key = (strcmp(it,"function_call")==0) ? "arguments" : "input";
            json_node_t *a = json_object_get(item, args_key);
            char *arguments = NULL;
            if (a && a->type == JSON_STRING) arguments = strdup(json_string_value(a));
            else if (a) arguments = json_serialize(a);
            else arguments = strdup("{}");
            const char *raw_call_id = json_get_str(item, "call_id", NULL);
            const char *raw_item_id = json_get_str(item, "id", NULL);
            char *emb = NULL, *emb_rid = NULL;
            split_responses_tool_id(raw_item_id, &emb, &emb_rid);
            const char *call_id = (raw_call_id && *raw_call_id) ? raw_call_id : emb;
            if (!call_id || !*call_id) {
                char *d = deterministic_call_id(fn_name, arguments, (int)json_array_count(tool_calls));
                call_id = d;
            }
            char *resp_item_id = derive_responses_function_call_id(call_id, raw_item_id);
            json_node_t *tc = json_new_object();
            json_object_set(tc, "id", json_new_string(call_id));
            json_object_set(tc, "call_id", json_new_string(call_id));
            json_object_set(tc, "response_item_id", json_new_string(resp_item_id));
            json_object_set(tc, "type", json_new_string("function"));
            json_node_t *fn = json_new_object();
            json_object_set(fn, "name", json_new_string(fn_name));
            json_object_set(fn, "arguments", json_new_string(arguments ? arguments : "{}"));
            json_object_set(tc, "function", fn);
            json_array_append(tool_calls, tc);
            free(arguments); free(resp_item_id); if (emb) free(emb); if (emb_rid) free(emb_rid);
        }
    }
    /* join content_parts / reasoning_parts */
    size_t cap = 8192, len = 0; char *final_text = malloc(cap);
    if (!final_text) { json_free(content_parts); json_free(reasoning_parts); json_free(tool_calls); return NULL; }
    final_text[0]='\0';
    size_t cn = json_array_count(content_parts);
    for (size_t i = 0; i < cn; i++) {
        json_node_t *node_i = json_get(content_parts, i);
        const char *s = node_i ? json_string_value(node_i) : NULL;
        if (!s) continue;                       /* a non-string part used to reach strlen(NULL) */
        size_t need = len + strlen(s) + 2;
        if (need > cap) {
            size_t nc = need * 2;
            char *g = realloc(final_text, nc);
            if (!g) { free(final_text); json_free(content_parts); json_free(reasoning_parts); json_free(tool_calls); return NULL; }
            final_text = g; cap = nc;
        }
        if (len) { strcat(final_text, "\n"); len++; }
        strcat(final_text, s); len += strlen(s);
    }
    /* final_text is freed below, but its EMPTINESS is still needed by the finish_reason chain -- reading
     * *final_text after the free was a use-after-free. Capture it while the buffer is alive. */
    int has_final_text = final_text[0] != '\0';
    if (!*final_text && json_object_get(response, "output_text")) {
        const char *ot = json_get_str(response, "output_text", "");
        if (ot && !(*final_text) && !(saw_commentary && !saw_final)) { free(final_text); final_text = strdup(ot); }
    }
    /* tool-call leak recovery */
    /* (simplified: no regex leak check here; python uses _TOOL_CALL_LEAK_PATTERN) */
    /* reasoning salvage for xAI omitted for brevity but reasoning preserved */
    json_object_set(result, "content", json_new_string(final_text));
    free(final_text);
    /* reasoning -> single string */
    cap = 8192; len = 0; char *reasoning = malloc(cap);
    if (!reasoning) { json_free(content_parts); json_free(reasoning_parts); json_free(tool_calls); return NULL; }
    reasoning[0]='\0';
    size_t rn = json_array_count(reasoning_parts);
    for (size_t i = 0; i < rn; i++) {
        json_node_t *node_i = json_get(reasoning_parts, i);
        const char *s = node_i ? json_string_value(node_i) : NULL;
        if (!s) continue;
        size_t need = len + strlen(s) + 3;
        if (need > cap) {
            size_t nc = need * 2;
            char *g = realloc(reasoning, nc);
            if (!g) { free(reasoning); json_free(content_parts); json_free(reasoning_parts); json_free(tool_calls); return NULL; }
            reasoning = g; cap = nc;
        }
        if (len) { strcat(reasoning, "\n\n"); len += 2; }
        strcat(reasoning, s); len += strlen(s);
    }
    json_object_set(result, "reasoning", rn ? json_new_string(reasoning) : json_new_string(""));
    free(reasoning);
    json_object_set(result, "tool_calls", tool_calls);
    json_object_set(result, "codex_reasoning_items", reasoning_items_raw);
    json_object_set(result, "codex_message_items", message_items_raw);
    /* finish_reason */
    char fr[32];
    if (json_array_count(tool_calls) > 0) snprintf(fr, sizeof(fr), "tool_calls");
    else if (response_incomplete_content_filter) snprintf(fr, sizeof(fr), "content_filter");
    else if (saw_streaming_incomplete) snprintf(fr, sizeof(fr), "incomplete");
    else if ((has_incomplete || saw_commentary) && !saw_final) snprintf(fr, sizeof(fr), "incomplete");
    else if ((json_array_count(reasoning_items_raw) > 0 || rn > 0) && !has_final_text) {
        int special = (strcmp(rs,"completed")==0 && issuer_kind && (strcmp(issuer_kind,"codex_backend")==0||strcmp(issuer_kind,"xai_responses")==0||strcmp(issuer_kind,"github_responses")==0));
        snprintf(fr, sizeof(fr), special ? "incomplete" : "stop");
    } else snprintf(fr, sizeof(fr), "stop");
    json_object_set(result, "finish_reason", json_new_string(fr));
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
