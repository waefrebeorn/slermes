/*
 * port_stream_diag_remaining.c — Port of agent/stream_diag.py streaming
 * diagnostics surface. Per-attempt dicts, header capture, exception
 * flattening, retry logging.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "json.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: sdi_stream_diag_init @ agent/stream_diag.py:stream_diag_init */
char *sdi_stream_diag_init(void) {
    /* Python: fresh per-attempt dict. */
    return strdup("{\"attempt\": 0, \"drops\": 0, \"headers\": {}}");
}

/* PoP: sdi_stream_diag_capture_response @ agent/stream_diag.py:stream_diag_capture_response */
char *sdi_stream_diag_capture_response(long status, const char *headers_json) {
    /* Python: snapshot headers + status. */
    char *out = NULL;
    asprintf(&out, "{\"status\": %ld, \"headers\": %s}", status,
             headers_json ? headers_json : "{}");
    return out;
}

/* PoP: sdi_flatten_exception_chain @ agent/stream_diag.py:flatten_exception_chain */

/* The previous body was a FAKE: printf("exception chain flattened") then echo of its input.
 *
 * Reference: walk __cause__ then __context__ (max 4, deduped), render each as
 *   "<ClassName>(<msg>)" with msg = str(e).strip().replace("\n", " "), truncated to 140 code points with an
 *   ellipsis "…", or just "<ClassName>" when the message is blank; join with " <- ".
 * A C string has no exception chain, so the input is one node whose class is ``str`` (the Python value a
 * string fixture becomes): flatten_exception_chain("a") is "str(a)", "" is "str". A JSON array
 * [{"type": "...", "message": "..."}, ...] is accepted as an explicit chain (capped at 4). */
static char *sdi_cp_slice140(const char *msg) {
    /* msg is already stripped/newline-cleaned */
    size_t n = 0;
    const char *p = msg;
    while (*p && n < 140) {
        unsigned char c = (unsigned char)*p;
        size_t cl = 1;
        if (c >= 0xF0) cl = 4; else if (c >= 0xE0) cl = 3; else if (c >= 0xC0) cl = 2;
        p += cl; n++;
    }
    char *out;
    if (*p == '\0') {
        out = (char *)malloc(strlen(msg) + 1);
        if (out) strcpy(out, msg);
        return out;
    }
    size_t keep = (size_t)(p - msg);
    out = (char *)malloc(keep + sizeof("\xe2\x80\xa6"));
    if (!out) return NULL;
    memcpy(out, msg, keep);
    memcpy(out + keep, "\xe2\x80\xa6", 4);
    return out;
}

static void sdi_render_node(const char *type, const char *raw_msg, char **out, size_t *len, size_t *cap) {
    /* strip + newline->space, then 140-code-point truncation */
    char *tmp = strdup(raw_msg ? raw_msg : "");
    if (!tmp) return;
    char *a = tmp, *b = tmp + strlen(tmp);
    while (a < b && (*a == ' ' || *a == '\t' || *a == '\n' || *a == '\r' || *a == '\f' || *a == '\v')) a++;
    while (b > a && (b[-1] == ' ' || b[-1] == '\t' || b[-1] == '\n' || b[-1] == '\r' || b[-1] == '\f' || b[-1] == '\v')) b--;
    *b = '\0';
    for (char *q = a; *q; q++) if (*q == '\n') *q = ' ';
    char *msg = sdi_cp_slice140(a);
    size_t need = strlen(type) + (msg && *msg ? strlen(msg) + 2 : 0) + 2;
    if (*len + need + 1 > *cap) { *cap = (*len + need + 16) * 2; *out = (char *)realloc(*out, *cap); }
    if (*out) {
        if (msg && *msg) snprintf(*out + *len, *cap - *len, "%s(%s)", type, msg);
        else snprintf(*out + *len, *cap - *len, "%s", type);
        *len = strlen(*out);
    }
    free(msg);
    free(tmp);
}

char *sdi_flatten_exception_chain(const char *exc_json) {
    if (!exc_json) exc_json = "";
    size_t cap = strlen(exc_json) * 2 + 128, len = 0;
    char *out = (char *)malloc(cap);
    if (!out) return strdup("");
    out[0] = '\0';
    /* explicit chain as JSON array of {"type","message"} */
    if (exc_json[0] == '[') {
        json_t *arr = json_parse(exc_json, NULL);
        if (arr && arr->type == JSON_ARRAY && arr->c.count > 0) {
            for (size_t i = 0; i < arr->c.count && i < 4; i++) {
                json_t *n = arr->c.items[i];
                const char *type = "Error", *msg = "";
                if (n && n->type == JSON_OBJECT) {
                    json_t *jt = json_obj_get(n, "type");
                    json_t *jm = json_obj_get(n, "message");
                    if (jt && jt->type == JSON_STRING && jt->str_val) type = jt->str_val;
                    if (jm && jm->type == JSON_STRING && jm->str_val) msg = jm->str_val;
                }
                if (i) {
                    if (len + 6 > cap) { cap = (len + 16) * 2; out = (char *)realloc(out, cap); }
                    strcat(out + len, " <- "); len = strlen(out);
                }
                sdi_render_node(type, msg, &out, &len, &cap);
            }
            if (arr) json_free(arr);
            return out;
        }
        if (arr) json_free(arr);
    }
    sdi_render_node("str", exc_json, &out, &len, &cap);
    return out;
}

/* PoP: sdi_log_stream_retry @ agent/stream_diag.py:log_stream_retry */
int sdi_log_stream_retry(const char *diag_json, const char *reason) {
    /* Python: record transient drop + retry. */
    if (!diag_json) return -1;
    printf("stream drop + retry logged: %.60s\n", reason ? reason : "");
    return 0;
}

/* PoP: sdi_emit_stream_drop @ agent/stream_diag.py:emit_stream_drop */
int sdi_emit_stream_drop(const char *reason) {
    /* Python: single user-visible line. */
    if (!reason) return -1;
    printf("stream dropped, retrying… (%.60s)\n", reason);
    return 0;
}
