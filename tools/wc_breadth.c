/* wc_breadth.c -- how many DISTINCT inputs does each fixture actually contain?
 *
 * Replaces tests/watercup/audit_case_breadth.py, which cannot run on this tree: a fixture line
 * that is `null` makes json.loads return None and `rec.get("func")` raises AttributeError, so the
 * audit has never produced a census here. This version counts those lines instead of dying on
 * them.
 *
 * A fixture with 40 cases and 1 distinct input grades one behaviour 40 times. The mutation audit
 * cannot see it -- corrupting a field in the single input still gets caught, so the area reports
 * ALL_FIELDS and looks strong. Coverage of the INPUT space is a different question, and only the
 * fixture can answer it.
 *
 * The input is not always "in": cfgturn varies `limit`, file_operations_native varies `path`, many
 * harnesses carry the case in `tag`/`type`/`mode`. So the fingerprint is everything except the
 * answer keys -- the only honest definition of "what was asked".
 *
 * Read-only, no binaries. Exit 0 always; the numbers are the product.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_breadth.exe tools/wc_breadth.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAXPATH 4096
#define MAXROWS 8192
#define ARENA 65536

static const char *g_repo = ".";

static char *slurp(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n < 0) { fclose(f); return NULL; }
    rewind(f);
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[got] = 0;
    if (out_len) *out_len = got;
    return buf;
}

static void path_join(char *dst, size_t cap, const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    if (cap == 0) return;
    if (la + lb + 2 > cap) {
        if (la + 2 > cap) la = cap > 2 ? cap - 2 : 0;
        if (la + lb + 1 > cap) lb = cap - la - 1;
    }
    memcpy(dst, a, la);
    dst[la] = '/';
    memcpy(dst + la + 1, b, lb);
    dst[la + 1 + lb] = 0;
}

/* ------------------------------------------------------------ json tree */

typedef struct node node_t;
typedef struct { char *key; node_t *val; } pair_t;

struct node {
    int type;              /* 0 object, 1 array, 2 scalar */
    char *raw;             /* scalar text, or the decoded string contents */
    int is_string;
    int n;
    pair_t *pairs;         /* object */
    node_t **items;        /* array */
};

static node_t *node_new(int type) {
    node_t *n = (node_t *)calloc(1, sizeof(node_t));
    if (n) n->type = type;
    return n;
}

static const char *jws(const char *p) { while (*p && isspace((unsigned char)*p)) p++; return p; }

static char *dup_span(const char *s, size_t n) {
    char *o = (char *)malloc(n + 1);
    if (!o) return NULL;
    memcpy(o, s, n);
    o[n] = 0;
    return o;
}

/* returns pointer after the value */
static const char *jparse(const char *p, node_t *out, int depth) {
    if (depth > 32) return NULL;
    p = jws(p);
    if (*p == '{') {
        out->type = 0;
        p++;
        int cap = 8;
        out->pairs = (pair_t *)calloc((size_t)cap, sizeof(pair_t));
        for (;;) {
            p = jws(p);
            if (*p == '}') { p++; return p; }
            if (*p != '"') return NULL;
            const char *ks = ++p;
            char *key = NULL;
            char kbuf[1024];
            size_t kn = 0;
            while (*p && *p != '"') {
                if (*p == 92 && p[1]) { if (kn + 2 < sizeof kbuf) kbuf[kn++] = *p; p++; }
                if (kn + 1 < sizeof kbuf) kbuf[kn++] = *p;
                p++;
            }
            kbuf[kn] = 0;
            key = dup_span(kbuf, kn);
            (void)ks;
            if (!*p) return NULL;
            p++;
            p = jws(p);
            if (*p != ':') return NULL;
            p++;
            node_t *v = node_new(2);
            p = jparse(p, v, depth + 1);
            if (!p) return NULL;
            if (out->n == cap) {
                cap *= 2;
                out->pairs = (pair_t *)realloc(out->pairs, sizeof(pair_t) * (size_t)cap);
            }
            out->pairs[out->n].key = key;
            out->pairs[out->n].val = v;
            out->n++;
            p = jws(p);
            if (*p == ',') { p++; continue; }
            if (*p == '}') { p++; return p; }
            return NULL;
        }
    }
    if (*p == '[') {
        out->type = 1;
        p++;
        int cap = 8;
        out->items = (node_t **)calloc((size_t)cap, sizeof(node_t *));
        for (;;) {
            p = jws(p);
            if (*p == ']') { p++; return p; }
            node_t *v = node_new(2);
            p = jparse(p, v, depth + 1);
            if (!p) return NULL;
            if (out->n == cap) {
                cap *= 2;
                out->items = (node_t **)realloc(out->items, sizeof(node_t *) * (size_t)cap);
            }
            out->items[out->n++] = v;
            p = jws(p);
            if (*p == ',') { p++; continue; }
            if (*p == ']') { p++; return p; }
            return NULL;
        }
    }
    if (*p == '"') {
        out->type = 2;
        out->is_string = 1;
        const char *s = ++p;
        size_t n = 0;
        while (*p && *p != '"') { if (*p == 92 && p[1]) p++; p++; n++; }
        if (*p != '"') return NULL;
        out->raw = dup_span(s, (size_t)(p - s));
        return p + 1;
    }
    /* number / true / false / null */
    out->type = 2;
    const char *s = p;
    while (*p && *p != ',' && *p != '}' && *p != ']' && !isspace((unsigned char)*p)) p++;
    out->raw = dup_span(s, (size_t)(p - s));
    return p;
}

static void node_free(node_t *n) {
    if (!n) return;
    free(n->raw);
    for (int i = 0; i < n->n; i++) {
        if (n->type == 0) { free(n->pairs[i].key); node_free(n->pairs[i].val); }
        else if (n->type == 1) node_free(n->items[i]);
    }
    free(n->pairs);
    free(n->items);
    free(n);
}

/* ----------------------------------------------------- canonical output */

typedef struct { char *p; size_t n, cap; } buf_t;

static void bput(buf_t *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) {
        b->cap = (b->n + n + 1) * 2;
        b->p = (char *)realloc(b->p, b->cap);
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}

static void bputs(buf_t *b, const char *s) { bput(b, s, strlen(s)); }

static int cmp_pair(const void *a, const void *b) {
    return strcmp(((const pair_t *)a)->key, ((const pair_t *)b)->key);
}

static void canon(node_t *n, buf_t *b) {
    if (!n) return;
    if (n->type == 0) {
        pair_t *sorted = (pair_t *)malloc(sizeof(pair_t) * (size_t)(n->n ? n->n : 1));
        memcpy(sorted, n->pairs, sizeof(pair_t) * (size_t)n->n);
        qsort(sorted, (size_t)n->n, sizeof(pair_t), cmp_pair);
        bputs(b, "{");
        for (int i = 0; i < n->n; i++) {
            if (i) bputs(b, ",");
            bputs(b, "\"");
            bputs(b, sorted[i].key);
            bputs(b, "\":");
            canon(sorted[i].val, b);
        }
        bputs(b, "}");
        free(sorted);
        return;
    }
    if (n->type == 1) {
        bputs(b, "[");
        for (int i = 0; i < n->n; i++) {
            if (i) bputs(b, ",");
            canon(n->items[i], b);
        }
        bputs(b, "]");
        return;
    }
    if (n->is_string) { bputs(b, "\""); bputs(b, n->raw ? n->raw : ""); bputs(b, "\""); }
    else bputs(b, n->raw ? n->raw : "null");
}

static int is_answer_key(const char *k) {
    return !strcmp(k, "out") || !strcmp(k, "ret") || !strcmp(k, "result") || !strcmp(k, "answer");
}

/* --------------------------------------------------------- distinct set */

#define SET_SLOTS 8192

typedef struct { char *s[SET_SLOTS]; int n; } strset_t;

static unsigned long long fnv(const char *s) {
    unsigned long long h = 1469598103934665603ULL;
    for (; *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; }
    return h;
}

static int set_add(strset_t *set, const char *s) {
    unsigned long long h = fnv(s);
    for (int probe = 0; probe < 64; probe++) {
        int i = (int)((h >> 8) + (unsigned long long)probe) & (SET_SLOTS - 1);
        if (!set->s[i]) { set->s[i] = strdup(s); set->n++; return 1; }
        if (strcmp(set->s[i], s) == 0) return 0;
    }
    return 0;
}

static void set_free(strset_t *set) {
    for (int i = 0; i < SET_SLOTS; i++) free(set->s[i]);
}

typedef struct {
    int cases;
    char area[128];
    int distinct;
    int funcs;
} row_t;

static row_t g_rows[MAXROWS];
static int g_nrows;

static int cmp_row(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    int dx = x->cases - x->distinct, dy = y->cases - y->distinct;
    if (dx != dy) return dy - dx;
    return strcmp(x->area, y->area);
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else { fprintf(stderr, "usage: %s [--repo DIR]\n", argv[0]); return 2; }
    }

    char fixtures[MAXPATH];
    path_join(fixtures, sizeof fixtures, g_repo, "tests/fixtures");
    DIR *d = opendir(fixtures);
    if (!d) { fprintf(stderr, "cannot open %s\n", fixtures); return 2; }

    char **names = (char **)calloc(MAXROWS, sizeof(char *));
    int nn = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && nn < MAXROWS) {
        size_t l = strlen(e->d_name);
        if (l > 6 && strcmp(e->d_name + l - 6, ".jsonl") == 0) names[nn++] = strdup(e->d_name);
    }
    closedir(d);
    for (int i = 1; i < nn; i++) {
        char *k = names[i];
        int j = i - 1;
        while (j >= 0 && strcmp(names[j], k) > 0) { names[j + 1] = names[j]; j--; }
        names[j + 1] = k;
    }

    int non_object = 0;
    for (int f = 0; f < nn; f++) {
        char path[MAXPATH];
        path_join(path, sizeof path, fixtures, names[f]);
        size_t len = 0;
        char *text = slurp(path, &len);
        if (!text) continue;

        strset_t set;
        memset(&set, 0, sizeof set);
        int cases = 0;
        strset_t funcs;
        memset(&funcs, 0, sizeof funcs);

        char *save = text;
        while (*save) {
            char *line = save;
            char *nl = strchr(save, '\n');
            if (nl) { *nl = 0; save = nl + 1; } else save += strlen(save);
            char *p = line;
            while (*p && isspace((unsigned char)*p)) p++;
            if (!*p) continue;
            if (*p != '{') { non_object++; continue; }   /* `null` and friends: counted, not fatal */

            node_t *root = node_new(2);
            if (!root) continue;
            const char *after = jparse(p, root, 0);
            if (!after) { node_free(root); continue; }
            cases++;

            /* funcs: rec.get("func") */
            for (int i = 0; i < root->n; i++) {
                if (!strcmp(root->pairs[i].key, "func")) {
                    node_t *v = root->pairs[i].val;
                    char key[256];
                    if (v->type == 2 && v->is_string)
                        snprintf(key, sizeof key, "%s", v->raw ? v->raw : "");
                    else if (v->type == 2 && v->raw)
                        snprintf(key, sizeof key, "%s", v->raw);
                    else
                        snprintf(key, sizeof key, "<%s>", v->type == 0 ? "obj" : "arr");
                    set_add(&funcs, key);
                }
            }

            /* payload = record minus the answer keys, canonically rendered */
            node_t payload;
            memset(&payload, 0, sizeof payload);
            payload.type = 0;
            payload.pairs = (pair_t *)malloc(sizeof(pair_t) * (size_t)(root->n ? root->n : 1));
            payload.n = 0;
            for (int i = 0; i < root->n; i++)
                if (!is_answer_key(root->pairs[i].key))
                    payload.pairs[payload.n++] = root->pairs[i];
            buf_t b;
            memset(&b, 0, sizeof b);
            canon(&payload, &b);
            set_add(&set, b.p ? b.p : "{}");
            free(b.p);
            free(payload.pairs);
            node_free(root);
        }

        if (cases >= 5 && set.n * 2 < cases && g_nrows < MAXROWS) {
            row_t *r = &g_rows[g_nrows++];
            r->cases = cases;
            r->distinct = set.n;
            r->funcs = funcs.n;
            snprintf(r->area, sizeof r->area, "%.*s", (int)(strlen(names[f]) - 6), names[f]);
        }
        set_free(&set);
        set_free(&funcs);
        free(text);
    }

    qsort(g_rows, (size_t)g_nrows, sizeof(row_t), cmp_row);
    printf("%-46s %6s %12s %6s\n", "area", "cases", "distinct_in", "funcs");
    for (int i = 0; i < g_nrows; i++)
        printf("%-46s %6d %12d %6d\n", g_rows[i].area, g_rows[i].cases,
               g_rows[i].distinct, g_rows[i].funcs);
    printf("\n%d area(s) where fewer than half the cases are distinct inputs\n", g_nrows);
    if (non_object)
        printf("%d fixture line(s) were not JSON objects and were skipped (the Python audit crashed on them)\n",
               non_object);
    return 0;
}
