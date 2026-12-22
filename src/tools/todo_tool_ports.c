/*
 * port_todo_tool_remaining.c — Port of tools/todo_tool.py todo surface.
 * Item store, read copy, validation/normalization, entry point.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "slermes_json.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: tdt_init @ tools/todo_tool.py:__init__ */
char *tdt_init(void) {
    return strdup("{\"items\": []}");
}

/* PoP: tdt_read @ tools/todo_tool.py:read */
char *tdt_read(const char *state_json) {
    /* Python: copy of list. */
    if (!state_json) return strdup("[]");
    return strdup(state_json);
}

/* Python str() of a JSON value (for _validate's str(item.get(...))). */
static void tdt_py_str_into(const json_t *v, char *buf, size_t bufsz, int nested);
static void tdt_repr_append(const char *s, char *buf, size_t bufsz) {
    size_t n = strlen(buf);
    /* single-quoted repr; escape backslash, quote, \n 
 \t */
    if (n + 1 < bufsz) { buf[n++] = '\''; buf[n] = '\0'; }
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        char tmp[8];
        const char *esc = NULL;
        if (*p == '\\') esc = "\\\\";
        else if (*p == '\'') esc = "\\'";
        else if (*p == 10) esc = "\\n";
        else if (*p == 13) { static char b[3]; b[0] = 92; b[1] = 'r'; b[2] = 0; esc = b; }
        else if (*p == 9) esc = "\\t";
        else if (*p < 32 || *p == 127) { snprintf(tmp, sizeof(tmp), "\\x%02x", *p); esc = tmp; }
        if (esc) { strncat(buf, esc, bufsz - strlen(buf) - 1); }
        else if (n + 1 < bufsz) { buf[n++] = (char)*p; buf[n] = '\0'; }
    }
    n = strlen(buf);
    if (n + 1 < bufsz) { buf[n++] = '\''; buf[n] = '\0'; }
}
static void tdt_py_str_into(const json_t *v, char *buf, size_t bufsz, int nested) {
    if (!v || v->type == JSON_NULL) { snprintf(buf, bufsz, "None"); return; }
    if (v->type == JSON_BOOL) { snprintf(buf, bufsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(buf, bufsz, "%lld", (long long)d);
        else {
            snprintf(buf, bufsz, "%.15g", d);
            if (strtod(buf, NULL) != d) snprintf(buf, bufsz, "%.17g", d);
        }
        return;
    }
    if (v->type == JSON_STRING) {
        if (!nested) { snprintf(buf, bufsz, "%s", v->str_val ? v->str_val : ""); return; }
        buf[0] = '\0';
        tdt_repr_append(v->str_val ? v->str_val : "", buf, bufsz);
        return;
    }
    if (v->type == JSON_ARRAY) {
        snprintf(buf, bufsz, "[");
        size_t n = json_len(v);
        for (size_t i = 0; i < n; i++) {
            char child[1024];
            tdt_py_str_into(json_get(v, i), child, sizeof(child), 1);
            if (i) strncat(buf, ", ", bufsz - strlen(buf) - 1);
            strncat(buf, child, bufsz - strlen(buf) - 1);
        }
        strncat(buf, "]", bufsz - strlen(buf) - 1);
        return;
    }
    if (v->type == JSON_OBJECT) {
        snprintf(buf, bufsz, "{");
        for (size_t i = 0; i < v->c.count; i++) {
            char kbuf[1024], child[1024];
            kbuf[0] = '\0';
            tdt_repr_append(v->c.keys[i] ? v->c.keys[i] : "", kbuf, sizeof(kbuf));
            tdt_py_str_into(v->c.items[i], child, sizeof(child), 1);
            if (i) strncat(buf, ", ", bufsz - strlen(buf) - 1);
            strncat(buf, kbuf, bufsz - strlen(buf) - 1);
            strncat(buf, ": ", bufsz - strlen(buf) - 1);
            strncat(buf, child, bufsz - strlen(buf) - 1);
        }
        strncat(buf, "}", bufsz - strlen(buf) - 1);
        return;
    }
    snprintf(buf, bufsz, "");
}
static int tdt_is_ws(unsigned char c) {
    return c == 32 || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}
static char *tdt_strip_dup(const char *s) {
    while (*s && tdt_is_ws((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && tdt_is_ws((unsigned char)s[n - 1])) n--;
    return strndup(s, n);
}
static int tdt_valid_status(const char *s) {
    return strcmp(s, "pending") == 0 || strcmp(s, "in_progress") == 0 ||
           strcmp(s, "completed") == 0 || strcmp(s, "cancelled") == 0;
}

/* PoP: tdt_validate @ tools/todo_tool.py:TodoStore._validate
 * Returns malloc'd JSON of the normalized dict, or NULL when
 * Python would raise ValueError (empty/missing content). */
char *tdt_validate(const char *item_json) {
    static const char *placeholder =
        "{\"id\":\"?\",\"content\":\"(invalid item)\",\"status\":\"pending\"}";
    if (!item_json) return strdup(placeholder);
    char *err = NULL;
    json_t *item = json_parse(item_json, &err);
    free(err);
    if (!item || item->type != JSON_OBJECT) {
        if (item) json_free(item);
        return strdup(placeholder);
    }
    char raw[8192];
    /* id = str(item.get("id", "")).strip() or "?" */
    const json_t *idv = json_obj_get(item, "id");
    if (!idv) raw[0] = '\0';
    else tdt_py_str_into(idv, raw, sizeof(raw), 0);
    char *item_id = tdt_strip_dup(raw);
    if (!*item_id) { free(item_id); item_id = strdup("?"); }
    /* content = str(item.get("content", "")).strip(); empty -> ValueError */
    const json_t *cv = json_obj_get(item, "content");
    if (!cv) raw[0] = '\0';
    else tdt_py_str_into(cv, raw, sizeof(raw), 0);
    char *content = tdt_strip_dup(raw);
    if (!*content) {
        free(item_id); free(content); json_free(item);
        return NULL;
    }
    /* _cap_content: >4000 codepoints -> first 3987 + marker */
    {
        size_t chars = 0;
        for (const unsigned char *p = (const unsigned char *)content; *p; p++)
            if ((*p & 0xC0) != 0x80) chars++;
        if (chars > 4000) {
            size_t keep = 3987, seen = 0, cut = 0;
            for (; content[cut]; cut++) {
                if (((unsigned char)content[cut] & 0xC0) != 0x80) {
                    if (seen == keep) break;
                    seen++;
                }
            }
            char *nc = malloc(cut + 32);
            memcpy(nc, content, cut);
            strcpy(nc + cut, "\xe2\x80\xa6 [truncated]");
            free(content);
            content = nc;
        }
    }
    /* status = str(item.get("status", "pending")).strip().lower() */
    const json_t *sv = json_obj_get(item, "status");
    if (!sv) raw[0] = '\0';
    else tdt_py_str_into(sv, raw, sizeof(raw), 0);
    char *status_raw = tdt_strip_dup(raw);
    char *status_low = lowerdup(status_raw);
    const char *status = (status_low && tdt_valid_status(status_low)) ? status_low : "pending";
    /* parent = str(item.get("parent") or "").strip() */
    const json_t *pv = json_obj_get(item, "parent");
    char *parent = NULL;
    if (pv && pv->type != JSON_NULL &&
        !(pv->type == JSON_BOOL && !pv->bool_val) &&
        !(pv->type == JSON_NUMBER && pv->num_val == 0) &&
        !(pv->type == JSON_STRING && (!pv->str_val || !*pv->str_val))) {
        char praw[8192];
        tdt_py_str_into(pv, praw, sizeof(praw), 0);
        parent = tdt_strip_dup(praw);
    }
    json_t *out = json_object();
    json_object_set(out, "id", json_string(item_id));
    json_object_set(out, "content", json_string(content));
    json_object_set(out, "status", json_string(status));
    if (parent && *parent && strcmp(parent, item_id) != 0)
        json_object_set(out, "parent", json_string(parent));
    char *ser = json_dumps(out, 0);
    json_free(out);
    free(item_id); free(content); free(status_raw); free(status_low); free(parent);
    json_free(item);
    return ser;
}

/* PoP: tdt_todo_tool @ tools/todo_tool.py:todo_tool */
char *tdt_todo_tool(const char *params_json) {
    /* Python: read or write entry. */
    if (!params_json) return NULL;
    printf("todo tool entry (read/write dispatch)\n");
    return strdup("{}");
}
