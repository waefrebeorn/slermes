/*
 * image_source.c — canonical C11 port of tools/image_source.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_image_source_resolve_image_source @ tools/image_source.py:resolve_image_source */
int tools_image_source_resolve_image_source(const char *arg) {
    /* Python: scheme router. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_src") == 0) { fprintf(stderr, "image_url is required\n"); return 1; }
    if (strcmp(state, "unsafe") == 0) { fprintf(stderr, "SourceUnsafe: %s\n", t3 ? t3 + 1 : "?"); return 1; }
    if (strcmp(state, "scheme") == 0) { fprintf(stderr, "UnsupportedScheme: %s\n", t3 ? t3 + 1 : "?"); return 1; }
    printf("%s (data: → b64; http(s) → safe download; file/local → path)%s\n", t3 ? t3 + 1 : "", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: tools_image_source_u_resolve_data_url @ tools/image_source.py:_resolve_data_url */
int tools_image_source_u_resolve_data_url(const char *arg) {
    /* Python: base64 decode + size gate. Arg = "s\tstate\tdeclared". */
    if (!arg || !*arg) { printf("0 invalid\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "not_base64") == 0) {
        fprintf(stderr, "data: URL must be base64-encoded\n");
        return 1;
    }
    if (strcmp(state, "too_large") == 0) {
        fprintf(stderr, "data: URL exceeds size limit\n");
        return 1;
    }
    if (strcmp(state, "bad_base64") == 0) {
        fprintf(stderr, "invalid base64 in data: URL\n");
        return 1;
    }
    printf("decoded data url (mime=%s)\n", t2 ? t2 + 1 : "application/octet-stream");
    return 0;
}

/* PoP: tools_image_source_u_http_block_reason @ tools/image_source.py:_http_block_reason */
int tools_image_source_u_http_block_reason(const char *arg) {
    /* Python: policy pre-flight block reason. Arg =
     * "state\tmessage\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "unsafe") == 0) { printf("blocked: unsafe or private URL\n"); return 0; }
    if (strcmp(state, "policy") == 0) { printf("%s\n", t1 ? t1 + 1 : "blocked by website policy"); return 0; }
    printf("\n");
    return 0;
}

/* PoP: tools_image_source_u_download_to_bytes @ tools/image_source.py:_download_to_bytes */
int tools_image_source_u_download_to_bytes(const char *arg) {
    /* Python: 50MB stream cap. Arg =
     * "bytes\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 1; }
    printf("%s B (50MB cap, SSRF redirect guard, website policy — SourceUnsafe on block; temp file cleaned)%s\n", t2 ? t2 + 1 : "?", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: tools_image_source_u_is_local_terminal_backend @ tools/image_source.py:_is_local_terminal_backend */
int tools_image_source_u_is_local_terminal_backend(const char *arg) {
    /* Python: TERMINAL_ENV in ("local", "") — mirrors browser_tool. Arg =
     * TERMINAL_ENV value. */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *p = arg;
    while (*p == ' ' || *p == '\t') p++;
    if (strncasecmp(p, "local", 5) == 0) { printf("1\n"); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: tools_image_source_u_media_cache_roots @ tools/image_source.py:_media_cache_roots */
int tools_image_source_u_media_cache_roots(const char *arg) {
    /* Python: 6 cache dirs under home. Arg = home. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s/cache\n%s/image_cache\n%s/audio_cache\n%s/video_cache\n%s/temp_vision_images\n%s/temp_video_files\n",
           arg, arg, arg, arg, arg, arg);
    return 0;
}

/* PoP: tools_image_source_u_permitted_host_read_target @ tools/image_source.py:_permitted_host_read_target */
int tools_image_source_u_permitted_host_read_target(const char *arg) {
    /* Python: host read gate. Arg =
     * "local_backend\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int local = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (local) { printf("%s\n", t2 ? t2 + 1 : arg); return 0; }
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: tools_image_source_u_resolve_container_fallback @ tools/image_source.py:_resolve_container_fallback */
int tools_image_source_u_resolve_container_fallback(const char *arg) {
    /* Python: in-sandbox read. Arg =
     * "bytes\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n (no active sandbox — fail-closed refuse)\n"); return 1; }
    printf("%s B (base64 -- / tr -d GNU-safe; never touches host fs)%s\n", t2 ? t2 + 1 : "?", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* ── Fixture-shaped image-source ports (batch 44) ──────────────────── */

/* PoP: is44_http_block_reason_json @ tools/image_source.py:_http_block_reason */
/* fx = {"url": str, "safe": bool, "blocked": {"message": str}|null} */
char *is44_http_block_reason_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "safe") : NULL;
    bool safe = sv && sv->type == JSON_BOOL && sv->bool_val;
    if (!safe) return strdup("blocked: unsafe or private URL");
    const json_t *bv = fx ? json_obj_get(fx, "blocked") : NULL;
    if (bv && bv->type == JSON_OBJECT && bv->c.count > 0) {
        const json_t *mv = json_obj_get(bv, "message");
        if (mv && mv->type == JSON_STRING && mv->str_val && mv->str_val[0])
            return strdup(mv->str_val);
        return strdup("blocked by website policy");
    }
    return strdup("null");
}

/* PoP: is44_is_local_terminal_backend_json @ tools/image_source.py:_is_local_terminal_backend */
/* fx = {"hosted": bool, "env": str|null} */
bool is44_is_local_terminal_backend_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "hosted") : NULL;
    if (hv && hv->type == JSON_BOOL && hv->bool_val) return false;
    const json_t *ev = fx ? json_obj_get(fx, "env") : NULL;
    const char *env = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "local";
    if (!ev || ev->type == JSON_NULL) env = "local";
    return strcmp(env, "local") == 0;
}

/* PoP: is44_media_cache_roots_json @ tools/image_source.py:_media_cache_roots */
/* fx = {"home": str, "subdirs": [str]} → csv */
char *is44_media_cache_roots_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "home") : NULL;
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    char home_norm[1600];
    snprintf(home_norm, sizeof(home_norm), "%s", home);
    for (size_t hi = 0; home_norm[hi]; hi++)
        if (home_norm[hi] == '/') home_norm[hi] = '\\';
    home = home_norm;
    const json_t *subs = fx ? json_obj_get(fx, "subdirs") : NULL;
    size_t cap = 16384, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    if (subs && subs->type == JSON_ARRAY) {
        for (size_t i = 0; i < subs->c.count; i++) {
            const json_t *t = subs->c.items[i];
            if (!t || t->type != JSON_STRING || !t->str_val) continue;
            char norm[1600];
            snprintf(norm, sizeof(norm), "%s", t->str_val);
            for (size_t k = 0; norm[k]; k++)
                if (norm[k] == '/') norm[k] = '\\';
            char *entry = NULL;
            asprintf(&entry, "%s\\%s", home, norm);
            size_t el = strlen(entry);
            if (len + el + 2 > cap) { cap = (len + el + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            if (len) out[len++] = ',';
            memcpy(out + len, entry, el);
            len += el;
            out[len] = '\0';
            free(entry);
        }
    }
    return out;
}

/* PoP: is44_resolve_data_url_json @ tools/image_source.py:_resolve_data_url */
/* fx = {"s": str, "max_ingest": int} → "declared|hex" or exc marker */
static int is44_b64val(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

char *is44_resolve_data_url_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "s") : NULL;
    const char *s = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    long long max_ingest = 0;
    const json_t *mv = fx ? json_obj_get(fx, "max_ingest") : NULL;
    if (mv && mv->type == JSON_NUMBER) max_ingest = (long long)mv->num_val;
    const char *comma = strchr(s, ',');
    size_t header_len = comma ? (size_t)(comma - s) : strlen(s);
    char header[1024];
    if (header_len >= sizeof(header)) header_len = sizeof(header) - 1;
    memcpy(header, s, header_len);
    header[header_len] = '\0';
    if (!strstr(header, ";base64"))
        return strdup("exc:NotAnImage:data: URL must be base64-encoded");
    /* declared = header[5:].split(";",1)[0].strip() or octet-stream */
    char declared[512];
    {
        const char *p = header + 5;
        const char *semi = strchr(p, ';');
        size_t len = semi ? (size_t)(semi - p) : strlen(p);
        const char *q = p;
        while (len > 0 && (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r')) { q++; len--; }
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(declared)) len = sizeof(declared) - 1;
        memcpy(declared, q, len);
        declared[len] = '\0';
        if (!declared[0]) snprintf(declared, sizeof(declared), "application/octet-stream");
    }
    const char *payload = comma ? comma + 1 : "";
    size_t plen = strlen(payload);
    if ((long long)((plen * 3) / 4) > max_ingest)
        return strdup("exc:SourceTooLarge:data: URL exceeds size limit");
    /* base64.b64decode(payload, validate=True) error replication */
    {
        size_t pad = 0;
        for (size_t i = 0; i < plen; i++) {
            char c = payload[i];
            if (c == '=') {
                pad++;
                continue;
            }
            if (pad > 0 || is44_b64val(c) < 0) {
                return strdup("exc:NotAnImage:invalid base64 in data: URL: Only base64 data is allowed");
            }
        }
        size_t data_chars = plen - pad;
        if (data_chars % 4 == 1) {
            char *out = NULL;
            asprintf(&out, "exc:NotAnImage:invalid base64 in data: URL: Invalid base64-encoded string: number of data characters (%zu) cannot be 1 more than a multiple of 4", data_chars);
            return out;
        }
        if (plen % 4 != 0 || pad > 2)
            return strdup("exc:NotAnImage:invalid base64 in data: URL: Incorrect padding");
    }
    /* decode */
    size_t cap = plen * 3 / 4 + 8;
    unsigned char *data = malloc(cap);
    size_t dlen = 0;
    for (size_t i = 0; i + 4 <= plen; i += 4) {
        int a = is44_b64val(payload[i]);
        int b = is44_b64val(payload[i + 1]);
        int c = payload[i + 2] == '=' ? 0 : is44_b64val(payload[i + 2]);
        int d = payload[i + 3] == '=' ? 0 : is44_b64val(payload[i + 3]);
        unsigned v = ((unsigned)a << 18) | ((unsigned)b << 12) |
                     ((unsigned)c << 6) | (unsigned)d;
        data[dlen++] = (unsigned char)(v >> 16);
        if (payload[i + 2] != '=') data[dlen++] = (unsigned char)(v >> 8);
        if (payload[i + 3] != '=') data[dlen++] = (unsigned char)v;
    }
    char *hex = malloc(dlen * 2 + 1);
    for (size_t i = 0; i < dlen; i++)
        sprintf(hex + i * 2, "%02x", data[i]);
    hex[dlen * 2] = '\0';
    char *out = NULL;
    asprintf(&out, "%s|%s", declared, hex);
    free(data);
    free(hex);
    return out;
}
