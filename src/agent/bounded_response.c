/*
 * bounded_response.c — canonical C11 port of agent/bounded_response.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_bounded_response_read_streaming_error_body @ agent/bounded_response.py:read_streaming_error_body */
int agent_bounded_response_read_streaming_error_body(const char *arg) {
    /* Python: byte+deadline cap. Arg =
     * "truncated\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int truncated = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("error body read%s: %s\n", truncated ? " (capped/truncated)" : "", t2 ? t2 + 1 : "");
    return 0;
}


/* ── Fixture-shaped drain port ─────────────────────────────────────── */

static void bounded_append_utf8_replace(char **out, size_t *len, size_t *cap,
                                        const unsigned char *b, size_t n) {
    size_t i = 0;
    while (i < n) {
        unsigned char c = b[i];
        size_t need = 0;
        unsigned int cp = 0;
        if (c < 0x80) { need = 1; cp = c; }
        else if (c >= 0xC2 && c < 0xE0) { need = 2; cp = c & 0x1F; }
        else if (c >= 0xE0 && c < 0xF0) { need = 3; cp = c & 0x0F; }
        else if (c >= 0xF0 && c < 0xF5) { need = 4; cp = c & 0x07; }
        if (need == 0) {
            /* invalid lead: one U+FFFD, advance 1 */
            if (*len + 3 + 1 > *cap) {
                *cap = (*cap + 16) * 2;
                *out = realloc(*out, *cap);
            }
            (*out)[(*len)++] = (char)0xEF;
            (*out)[(*len)++] = (char)0xBF;
            (*out)[(*len)++] = (char)0xBD;
            i++;
            continue;
        }
        size_t have = 1;
        unsigned int mincp = (need == 1) ? 0 : (need == 2) ? 0x80 : (need == 3) ? 0x800 : 0x10000;
        int valid = 1;
        while (have < need) {
            if (i + have >= n) { valid = 0; break; } /* truncated */
            unsigned char cc = b[i + have];
            if ((cc & 0xC0) != 0x80) { valid = 0; break; }
            cp = (cp << 6) | (cc & 0x3F);
            have++;
        }
        if (!valid || cp < mincp || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
            /* maximal subpart = have valid continuation bytes consumed */
            if (*len + 3 + 1 > *cap) {
                *cap = (*cap + 16) * 2;
                *out = realloc(*out, *cap);
            }
            (*out)[(*len)++] = (char)0xEF;
            (*out)[(*len)++] = (char)0xBF;
            (*out)[(*len)++] = (char)0xBD;
            i += have;
            continue;
        }
        if (*len + need + 1 > *cap) {
            *cap = (*cap + 16) * 2;
            if (*cap < *len + need + 1) *cap = *len + need + 1;
            *out = realloc(*out, *cap);
        }
        memcpy(*out + *len, b + i, need);
        *len += need;
        i += need;
    }
}

/* PoP: bounded_error_body_join @ agent/bounded_response.py:read_streaming_error_body */
/* fx = {"chunks_hex": [hex,...], "raise_at": int|null,
 *       "max_bytes": int}. Mirrors the drain loop byte cap + utf-8
 * errors=replace decode. Caller frees. */
char *bounded_error_body_join(const json_t *fx) {
    long max_bytes = 65536;
    long raise_at = -1;
    const json_t *chunks = NULL;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *mb = json_obj_get(fx, "max_bytes");
        if (mb && mb->type == JSON_NUMBER) max_bytes = (long)mb->num_val;
        const json_t *ra = json_obj_get(fx, "raise_at");
        if (ra && ra->type == JSON_NUMBER) raise_at = (long)ra->num_val;
        chunks = json_obj_get(fx, "chunks_hex");
    }
    size_t cap = 128, len = 0;
    char *out = malloc(cap);
    if (!out) return NULL;
    out[0] = '\0';
    if (!chunks || chunks->type != JSON_ARRAY) return out;
    long total = 0;
    for (size_t idx = 0; idx < chunks->c.count; idx++) {
        if ((long)idx == raise_at) break; /* transport error: partial */
        json_t *_item = chunks->c.items[idx];
        const char *hex = (_item && _item->type == JSON_STRING && _item->str_val)
                              ? _item->str_val : "";
        size_t hlen = strlen(hex);
        size_t blen = hlen / 2;
        unsigned char *buf = malloc(blen + 1);
        if (!buf) break;
        size_t bi = 0;
        for (size_t k = 0; k + 1 < hlen && bi < blen; k += 2) {
            char tmp[3] = {hex[k], hex[k + 1], '\0'};
            buf[bi++] = (unsigned char)strtol(tmp, NULL, 16);
        }
        blen = bi;
        if (blen == 0) { free(buf); continue; }
        long remaining = max_bytes - total;
        if ((long)blen > remaining) {
            if (remaining > 0)
                bounded_append_utf8_replace(&out, &len, &cap, buf, remaining);
            free(buf);
            break; /* truncated */
        }
        bounded_append_utf8_replace(&out, &len, &cap, buf, blen);
        free(buf);
        total += (long)blen;
        if (len + 1 > cap) { cap = len + 1; out = realloc(out, cap); }
        if(!out) return NULL;
        out[len] = '\0';
    }
    if (len + 1 > cap) { cap = len + 1; out = realloc(out, cap); }
    out[len] = '\0';
    return out;
}

/* PoP: agent_bounded_response_u_safe_close @ agent/bounded_response.py:_safe_close */
int agent_bounded_response_u_safe_close(const char *arg) {
    /* Python: try: response.close() except: pass — REAL fd close. */
    if (!arg || !*arg) return 0;
    long fd = atol(arg);
    if (fd > 0) close((int)fd);
    return 0;
}

/* PoP: agent_bounded_response_read_error_body_or_default @ agent/bounded_response.py:read_error_body_or_default */
int agent_bounded_response_read_error_body_or_default(const char *arg) {
    /* Python: body text or None when empty. Arg = body (or empty). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}
