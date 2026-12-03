/* wc_double.c -- fields that carry JSON TEXT where the port expects a value.
 *
 * Replaces tests/watercup/audit_double_encoded.py, which cannot run on this tree: a fixture line
 * that is `null` reaches `rec.items()` and raises AttributeError, so it has never produced a
 * census here. This version counts those lines instead of dying on them.
 *
 * cron_delivery_preds held `"cfg": "{\"cron\":...}"` -- a JSON string containing JSON. The harness
 * passed the string to the port, which saw "not an object" and answered its default; the oracle
 * passed the string to Python, whose .get() raised and whose except answered the same default.
 * Both wrong, both agreeing, so `notify: false` graded as enabled and the whole predicate was
 * untested.
 *
 * The signal is mechanical: a field whose value is a STRING that itself parses to an object or
 * array. That is either a deliberate text payload the port parses itself, or a serialization
 * mistake that turned structured input into an opaque one -- this tool cannot tell which, so it
 * reports areas and fields, densest first, for review.
 *
 * Usage: wc_double [--repo DIR] [--limit N]
 * Exit 0 always.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_double.exe tools/wc_double.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#include "wc_json.h"

#define MAXPATH 4096
#define MAXROWS 8192
#define MAXPATHS 512
#define PATHLEN 256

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

static int is_answer_key(const char *k) {
    return !strcmp(k, "out") || !strcmp(k, "ret") || !strcmp(k, "result") ||
           !strcmp(k, "answer") || !strcmp(k, "trace") || !strcmp(k, "state");
}

typedef struct { char path[PATHLEN]; int count; } field_t;

typedef struct {
    char area[128];
    int nrec;
    int top;
    field_t fields[MAXPATHS];
    int nfields;
} row_t;

static void note_field(row_t *row, const char *path) {
    for (int i = 0; i < row->nfields; i++) {
        if (strcmp(row->fields[i].path, path) == 0) { row->fields[i].count++; return; }
    }
    if (row->nfields >= MAXPATHS) return;
    snprintf(row->fields[row->nfields].path, PATHLEN, "%s", path);
    row->fields[row->nfields].count = 1;
    row->nfields++;
}

/* Does this string carry JSON text that parses to an object or array? */
static int carries_json(const char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    if (*s != '[' && *s != '{') return 0;
    wc_node *n = wc_json_parse_whole(s);
    if (!n) return 0;
    int structured = (n->type == 0 || n->type == 1);
    wc_json_free(n);
    return structured;
}

static void scan_value(wc_node *v, const char *path, row_t *row) {
    if (!v) return;
    if (v->type == 2 && v->is_string) {
        if (v->raw && strlen(v->raw) > 1 && carries_json(v->raw)) note_field(row, path);
        return;
    }
    if (v->type == 0) {
        for (int i = 0; i < v->n; i++) {
            char sub[PATHLEN];
            if (path[0]) snprintf(sub, sizeof sub, "%s.%s", path, v->pairs[i].key);
            else snprintf(sub, sizeof sub, "%s", v->pairs[i].key);
            scan_value(v->pairs[i].val, sub, row);
        }
        return;
    }
    if (v->type == 1) {
        for (int i = 0; i < v->n; i++) {
            char sub[PATHLEN];
            snprintf(sub, sizeof sub, "%s[%d]", path, i);
            scan_value(v->items[i], sub, row);
        }
    }
}

typedef struct { int top; int nrec; char area[128]; } sortrow_t;

static int cmp_sort(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    if (x->top != y->top) return y->top - x->top;
    if (x->nrec != y->nrec) return y->nrec - x->nrec;
    return -strcmp(x->area, y->area);       /* Python: rows.sort(reverse=True) */
}

static int cmp_field(const void *a, const void *b) {
    const field_t *x = (const field_t *)a, *y = (const field_t *)b;
    if (x->count != y->count) return y->count - x->count;
    return strcmp(x->path, y->path);
}

int main(int argc, char **argv) {
    int limit = 30;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) limit = atoi(argv[++i]);
        else { fprintf(stderr, "usage: %s [--repo DIR] [--limit N]\n", argv[0]); return 2; }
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

    row_t *rows = (row_t *)calloc(MAXROWS, sizeof(row_t));
    int nrows = 0;
    long skipped = 0;

    for (int f = 0; f < nn; f++) {
        char path[MAXPATH];
        path_join(path, sizeof path, fixtures, names[f]);
        size_t len = 0;
        char *text = slurp(path, &len);
        if (!text) continue;

        row_t row;
        memset(&row, 0, sizeof row);
        snprintf(row.area, sizeof row.area, "%.*s", (int)(strlen(names[f]) - 6), names[f]);

        char *save = text;
        while (*save) {
            char *line = save;
            char *nl = strchr(save, '\n');
            if (nl) { *nl = 0; save = nl + 1; } else save += strlen(save);
            if (*line == '\r') continue;
            char *p = line;
            while (*p && isspace((unsigned char)*p)) p++;
            if (!*p) continue;
            wc_node *root = wc_json_parse_whole(p);
            if (!root) { skipped++; continue; }
            if (root->type != 0) { skipped++; wc_json_free(root); continue; }
            row.nrec++;
            for (int i = 0; i < root->n; i++) {
                if (is_answer_key(root->pairs[i].key)) continue;
                scan_value(root->pairs[i].val, root->pairs[i].key, &row);
            }
            wc_json_free(root);
        }

        if (row.nfields && nrows < MAXROWS) {
            int top = 0;
            for (int i = 0; i < row.nfields; i++) if (row.fields[i].count > top) top = row.fields[i].count;
            row.top = top;
            rows[nrows++] = row;
        }
        free(text);
    }

    qsort(rows, (size_t)nrows, sizeof(row_t), cmp_sort);
    int show = nrows < limit ? nrows : limit;
    for (int i = 0; i < show; i++) {
        qsort(rows[i].fields, (size_t)rows[i].nfields, sizeof(field_t), cmp_field);
        printf("%-46s %4d/%4d rows  ", rows[i].area, rows[i].top, rows[i].nrec);
        for (int k = 0; k < rows[i].nfields && k < 3; k++)
            printf("%s%s x%d", k ? ", " : "", rows[i].fields[k].path, rows[i].fields[k].count);
        printf("\n");
    }
    printf("\n%d area(s) hold JSON text inside a field\n", nrows);
    if (skipped) printf("%ld fixture line(s) were not JSON objects and were skipped\n", skipped);
    return 0;
}
