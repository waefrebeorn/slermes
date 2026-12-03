/* wc_reach.c -- does the harness ever name the fields its fixture hands it?
 *
 * Replaces tests/watercup/audit_input_reach.py, which cannot run on this tree: a fixture line that is
 * `null` makes json.loads return None and `d.get("in")` raises AttributeError, so it has never
 * produced a census here. This version skips those lines and counts them.
 *
 * The thing it catches is real: cron_delivery_preds recorded 19 rows carrying
 * `in: {"is_dm": 0, "user_id": null}` while the harness read those keys at the TOP level of the line
 * -- bake had moved them under `in`. The port was never shown a single case, the oracle rebuilt its
 * inputs the same way, and the gate was green on two of the nineteen distinctions the fixture
 * appeared to make.
 *
 * The test is mechanical and deliberately weak: take the keys inside the fixture's `in` object and
 * look for them as string literals in the harness source. A harness that never names them cannot be
 * reading them by name -- it may still read an array by index or build a name dynamically, so this is
 * a worklist, not a verdict.
 *
 * Usage: wc_reach [--repo DIR] [--show N] [--limit N]
 * Exit 0 always.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -I tools -o tests/watercup/build/wc_reach.exe tools/wc_reach.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#include "wc_json.h"

#define MAXPATH 4096
#define MAXKEYS 256
#define MAXROWS 8192

static const char *g_repo = ".";
static int g_show = 15;
static int g_limit = 0;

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

/* `"in"` inside the header comment is not evidence of anything -- every harness file describes the
 * line format there. Strip comments before asking. */
static int mentions_in_code(const char *src) {
    size_t n = strlen(src);
    char *clean = (char *)malloc(n + 1);
    size_t o = 0;
    for (size_t i = 0; i < n; ) {
        if (src[i] == 47 && i + 1 < n && src[i + 1] == 47) {          /* // */
            while (i < n && src[i] != 10) i++;
            clean[o++] = 10;
            continue;
        }
        if (src[i] == 47 && i + 1 < n && src[i + 1] == 42) {          /* /* */
            i += 2;
            while (i + 1 < n && !(src[i] == 42 && src[i + 1] == 47)) i++;
            i += 2;
            continue;
        }
        clean[o++] = src[i++];
    }
    clean[o] = 0;
    int hit = strstr(clean, "\"in\"") != NULL;
    free(clean);
    return hit;
}

typedef struct { char area[128]; int nkeys; char sample[6][64]; int nsample; } row_t;
static row_t g_rows[MAXROWS];
static int g_nrows;

static int cmp_row(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    if (x->nkeys != y->nkeys) return y->nkeys - x->nkeys;   /* Python: sort(key=-n) */
    return strcmp(x->area, y->area);
}

static void add_key(char keys[][64], int *n, const char *k) {
    for (int i = 0; i < *n; i++) if (strcmp(keys[i], k) == 0) return;
    if (*n < MAXKEYS) snprintf(keys[*n], 64, "%s", k), (*n)++;
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--show") && i + 1 < argc) g_show = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) g_limit = atoi(argv[++i]);
        else { fprintf(stderr, "usage: %s [--repo DIR] [--show N] [--limit N]\n", argv[0]); return 2; }
    }

    char fix[MAXPATH], tests[MAXPATH];
    path_join(fix, sizeof fix, g_repo, "tests/fixtures");
    path_join(tests, sizeof tests, g_repo, "tests");

    DIR *d = opendir(fix);
    if (!d) { fprintf(stderr, "cannot open %s\n", fix); return 2; }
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

    int checked = 0, no_in = 0, skipped_lines = 0, forwarded = 0;
    for (int f = 0; f < nn; f++) {
        if (g_limit && f >= g_limit) break;
        size_t alen = strlen(names[f]) - 6;
        char area[128];
        snprintf(area, sizeof area, "%.*s", (int)alen, names[f]);

        char src_path[MAXPATH];
        snprintf(src_path, sizeof src_path, "%s/t_port_%s.c", tests, area);
        struct stat st;
        if (stat(src_path, &st) != 0) continue;

        char fix_path[MAXPATH];
        path_join(fix_path, sizeof fix_path, fix, names[f]);
        char *text = slurp(fix_path, NULL);
        if (!text) continue;

        char keys[MAXKEYS][64];
        int nkeys = 0, rows_with_in = 0;
        char *save = text;
        while (*save && rows_with_in < 3) {
            char *line = save;
            char *nl = strchr(save, '\n');
            if (nl) { *nl = 0; save = nl + 1; } else save += strlen(save);
            char *p = line;
            while (*p && isspace((unsigned char)*p)) p++;
            if (!*p) continue;
            wc_node *root = wc_json_parse_whole(p);
            if (!root) { skipped_lines++; continue; }
            if (root->type != 0) { wc_json_free(root); skipped_lines++; continue; }
            for (int i = 0; i < root->n; i++) {
                if (strcmp(root->pairs[i].key, "in") != 0) continue;
                wc_node *in = root->pairs[i].val;
                if (!in || in->type != 0) break;
                for (int k = 0; k < in->n; k++) add_key(keys, &nkeys, in->pairs[k].key);
                rows_with_in++;
                break;
            }
            wc_json_free(root);
        }
        free(text);

        if (!nkeys) { no_in++; continue; }
        checked++;

        char *src = slurp(src_path, NULL);
        if (!src) continue;
        int named = 0;
        for (int k = 0; k < nkeys; k++) {
            if (strstr(src, keys[k])) { named = 1; break; }
        }
        /* A "flow" harness never names the fixture's fields because it never unpacks them: it takes
         * the whole `in` object and hands it to the port (json_t *in = json_obj_get(rec, "in")).
         * The port then reads the keys. Excluding those first collapsed the blind list from 15 to
         * the ones that are actually blind -- the first version accused every flow harness. */
        int forwards = mentions_in_code(src);
        free(src);
        if (named) continue;
        if (forwards) { forwarded++; continue; }

        row_t *r = &g_rows[g_nrows];
        snprintf(r->area, sizeof r->area, "%s", area);
        r->nkeys = nkeys;
        /* Python prints sorted(keys)[:6] */
        char tmp[MAXKEYS][64];
        memcpy(tmp, keys, sizeof(char) * 64 * (size_t)nkeys);
        for (int a = 1; a < nkeys; a++) {
            char *v = strdup(tmp[a]);
            int b = a - 1;
            while (b >= 0 && strcmp(tmp[b], v) > 0) { snprintf(tmp[b + 1], 64, "%s", tmp[b]); b--; }
            snprintf(tmp[b + 1], 64, "%s", v);
            free(v);
        }
        r->nsample = nkeys < 6 ? nkeys : 6;
        for (int k = 0; k < r->nsample; k++) snprintf(r->sample[k], 64, "%s", tmp[k]);
        if (g_nrows < MAXROWS) g_nrows++;
    }

    qsort(g_rows, (size_t)g_nrows, sizeof(row_t), cmp_row);
    printf("%d harness(es) with an `in` object, %d without\n", checked, no_in);
    int shown = g_nrows < g_show ? g_nrows : g_show;
    for (int i = 0; i < shown; i++) {
        printf("  %-44s %3d input field(s), none named in the harness   e.g. ", g_rows[i].area,
               g_rows[i].nkeys);
        for (int k = 0; k < g_rows[i].nsample; k++)
            printf("%s%s", k ? ", " : "", g_rows[i].sample[k]);
        printf("\n");
    }
    printf("\n%d harness(es) never name a single input field their fixture provides\n", g_nrows);
    printf("%d harness(es) forward the whole `in` object to the port and never need to name a field\n",
           forwarded);
    if (skipped_lines) printf("%d fixture line(s) were not JSON objects and were skipped\n", skipped_lines);
    return 0;
}
