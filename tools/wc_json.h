/* wc_json.h -- the smallest JSON reader the census tools need.
 *
 * Not a conforming parser and not meant to be: it accepts the fixtures (one object per line,
 * nested objects/arrays, escaped strings) and refuses everything else, which is what a census
 * needs. Strings keep their escaped bytes; scalars keep their exact source text, so a value is
 * never re-rendered differently from what the fixture wrote.
 *
 * Free the tree with wc_json_free(); nodes are individually allocated because an arena realloc
 * moves memory out from under the pointers already handed to children (measured: a segfault the
 * moment a fixture grew past the first arena block).
 */
#ifndef WC_JSON_H
#define WC_JSON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct wc_node wc_node;
typedef struct { char *key; wc_node *val; } wc_pair;

struct wc_node {
    int type;            /* 0 object, 1 array, 2 scalar */
    char *raw;           /* scalar text, or the string's contents */
    int is_string;
    int n;
    wc_pair *pairs;
    wc_node **items;
};

static wc_node *wc_json_new(int type) {
    wc_node *n = (wc_node *)calloc(1, sizeof(wc_node));
    if (n) n->type = type;
    return n;
}

static const char *wc_json_ws(const char *p) {
    while (*p && isspace((unsigned char)*p)) p++;
    return p;
}

static char *wc_json_dup(const char *s, size_t n) {
    char *o = (char *)malloc(n + 1);
    if (!o) return NULL;
    memcpy(o, s, n);
    o[n] = 0;
    return o;
}

static const char *wc_json_parse(const char *p, wc_node *out, int depth);
static void wc_json_free(wc_node *n);

static const char *wc_json_parse_object(const char *p, wc_node *out, int depth) {
    out->type = 0;
    int cap = 8;
    out->pairs = (wc_pair *)calloc((size_t)cap, sizeof(wc_pair));
    if (!out->pairs) return NULL;
    p++;
    for (;;) {
        p = wc_json_ws(p);
        if (*p == '}') { p++; return p; }
        if (*p != '"') return NULL;
        p++;
        char kbuf[1024];
        size_t kn = 0;
        while (*p && *p != '"') {
            if (*p == 92 && p[1]) { if (kn + 2 < sizeof kbuf) kbuf[kn++] = *p; p++; }
            if (kn + 1 < sizeof kbuf) kbuf[kn++] = *p;
            p++;
        }
        if (*p != '"') return NULL;
        p++;
        kbuf[kn] = 0;
        p = wc_json_ws(p);
        if (*p != ':') return NULL;
        p++;
        wc_node *v = wc_json_new(2);
        if (!v) return NULL;
        p = wc_json_parse(p, v, depth + 1);
        if (!p) { wc_json_free(v); return NULL; }
        if (out->n == cap) {
            cap *= 2;
            wc_pair *np = (wc_pair *)realloc(out->pairs, sizeof(wc_pair) * (size_t)cap);
            if (!np) return NULL;
            out->pairs = np;
        }
        out->pairs[out->n].key = wc_json_dup(kbuf, kn);
        out->pairs[out->n].val = v;
        out->n++;
        p = wc_json_ws(p);
        if (*p == ',') { p++; continue; }
        if (*p == '}') { p++; return p; }
        return NULL;
    }
}

static const char *wc_json_parse_array(const char *p, wc_node *out, int depth) {
    out->type = 1;
    int cap = 8;
    out->items = (wc_node **)calloc((size_t)cap, sizeof(wc_node *));
    if (!out->items) return NULL;
    p++;
    for (;;) {
        p = wc_json_ws(p);
        if (*p == ']') { p++; return p; }
        wc_node *v = wc_json_new(2);
        if (!v) return NULL;
        p = wc_json_parse(p, v, depth + 1);
        if (!p) { wc_json_free(v); return NULL; }
        if (out->n == cap) {
            cap *= 2;
            wc_node **ni = (wc_node **)realloc(out->items, sizeof(wc_node *) * (size_t)cap);
            if (!ni) return NULL;
            out->items = ni;
        }
        out->items[out->n++] = v;
        p = wc_json_ws(p);
        if (*p == ',') { p++; continue; }
        if (*p == ']') { p++; return p; }
        return NULL;
    }
}

static const char *wc_json_parse(const char *p, wc_node *out, int depth) {
    if (depth > 32) return NULL;
    p = wc_json_ws(p);
    if (*p == '{') return wc_json_parse_object(p, out, depth);
    if (*p == '[') return wc_json_parse_array(p, out, depth);
    if (*p == '"') {
        out->type = 2;
        out->is_string = 1;
        const char *s = ++p;
        while (*p && *p != '"') { if (*p == 92 && p[1]) p++; p++; }
        if (*p != '"') return NULL;
        out->raw = wc_json_dup(s, (size_t)(p - s));
        return p + 1;
    }
    const char *s = p;
    while (*p && *p != ',' && *p != '}' && *p != ']' && !isspace((unsigned char)*p)) p++;
    out->type = 2;
    out->raw = wc_json_dup(s, (size_t)(p - s));
    return p;
}

static void wc_json_free(wc_node *n) {
    if (!n) return;
    for (int i = 0; i < n->n; i++) {
        if (n->type == 0) { free(n->pairs[i].key); wc_json_free(n->pairs[i].val); }
        else if (n->type == 1) wc_json_free(n->items[i]);
    }
    free(n->pairs);
    free(n->items);
    free(n->raw);
    free(n);
}

/* Parse a whole string as JSON; returns a node only when the ENTIRE text is one value. */
static wc_node *wc_json_parse_whole(const char *s) {
    wc_node *root = wc_json_new(2);
    if (!root) return NULL;
    const char *after = wc_json_parse(s, root, 0);
    if (!after) { wc_json_free(root); return NULL; }
    after = wc_json_ws(after);
    if (*after) { wc_json_free(root); return NULL; }
    return root;
}

#endif /* WC_JSON_H */
