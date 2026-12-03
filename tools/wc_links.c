/* wc_links.c -- gated functions that never reach the shipped binary.
 *
 * Replaces tests/watercup/audit_links_product.py, which crashes on this tree before printing
 * anything: a fixture line that is `null` makes json.loads return None and `rec.get(key)` raises
 * AttributeError. It has therefore never answered the question here.
 *
 * The question is worth answering: a port can be perfectly gated -- every area green -- and still be
 * dead in the product, because nothing calls it, the linker drops it, or its object is not on the
 * `slermes` link line. "The port is correct" and "the port is shipped" are different claims and only
 * the binary can settle the second.
 *
 * Method: every identifier of 6+ characters in slermes.exe, and every suffix of the first 24
 * characters of each (the port prefixes a python name: `_normalize_git_bash_path` is shipped as
 * `wo_normalize_git_bash_path`, so the python name is the SUFFIX -- matching bare names reported 769
 * areas absent that had shipped all along). Then, per fixture area, take the function names the
 * fixture selects and ask whether any of them is one of those suffixes.
 *
 * Caveat, and why this reports rather than fails: a static function the compiler inlined has no name
 * in the binary even though its code is there. A hit proves shipping; a miss is a question.
 *
 * Usage: wc_links [--repo DIR] [--limit N]
 * Exit 0 always.
 *
 * Build (winlibs):
 *   /c/msys64/usr/bin/bash -lc 'export PATH=/c/winlibs/mingw64/bin:/usr/bin:/bin;
 *     export LIBRARY_PATH=C:/winlibs/extra-libs; cd /c/Users/eman5/slermes &&
 *     gcc -std=c11 -O2 -I tools -o tests/watercup/build/wc_links.exe tools/wc_links.c'
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#include "wc_json.h"

#define MAXPATH 4096
#define MAXAREAS 8192
#define MAXFNS 64
#define SUFLEN 24
#define TABLE (1u << 22)

static const char *g_repo = ".";
static int g_limit = 0;
static int g_why = 0;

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

/* --------------------------------------------------------------- suffix set */

typedef struct { unsigned off; unsigned char len; unsigned char used; } ent_t;
static ent_t *g_tab;
static char *g_pool;
static size_t g_pool_n, g_pool_cap;

static unsigned hash_bytes(const char *s, size_t n) {
    unsigned h = 2166136261u;
    for (size_t i = 0; i < n; i++) { h ^= (unsigned char)s[i]; h *= 16777619u; }
    return h;
}

static unsigned pool_add(const char *s, size_t n) {
    if (g_pool_n + n + 1 > g_pool_cap) {
        size_t want = (g_pool_cap ? g_pool_cap * 2 : (1u << 20));
        while (want < g_pool_n + n + 1) want *= 2;
        char *np = (char *)realloc(g_pool, want);
        if (!np) return 0;
        g_pool = np;
        g_pool_cap = want;
    }
    unsigned off = (unsigned)g_pool_n;
    memcpy(g_pool + g_pool_n, s, n);
    g_pool[g_pool_n + n] = 0;
    g_pool_n += n + 1;
    return off;
}

static void suffix_add(const char *s, size_t n) {
    if (!n || n > SUFLEN) return;
    unsigned h = hash_bytes(s, n) & (TABLE - 1);
    for (unsigned probe = 0; probe < 128; probe++) {
        ent_t *e = &g_tab[(h + probe) & (TABLE - 1)];
        if (!e->used) {
            e->off = pool_add(s, n);
            e->len = (unsigned char)n;
            e->used = 1;
            return;
        }
        if (e->len == n && strncmp(g_pool + e->off, s, n) == 0) return;
    }
}

static int suffix_has(const char *s, size_t n) {
    if (!n || n > SUFLEN) return 0;
    unsigned h = hash_bytes(s, n) & (TABLE - 1);
    for (unsigned probe = 0; probe < 128; probe++) {
        const ent_t *e = &g_tab[(h + probe) & (TABLE - 1)];
        if (!e->used) return 0;
        if (e->len == n && strncmp(g_pool + e->off, s, n) == 0) return 1;
    }
    return 0;
}

static const char *lstrip_underscore(const char *s) {
    while (*s == '_') s++;
    return s;
}

/* ------------------------------------------------------------------ main */

typedef struct { char area[128]; char fns[MAXFNS][96]; int n; } row_t;
static row_t *g_rows;

/* --why: for names absent from the binary, is the port at least DEFINED somewhere in src/?
 * "exists but nothing calls it" and "was never ported" are different work, and the binary alone
 * cannot tell them apart -- botnotice_automatic_notices_allowed is a complete two-line port that no
 * call site reaches, while other absences have no C body at all. */
static char *g_srcblob;
static size_t g_srcblob_n;

static void load_src(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[MAXPATH];
        path_join(path, sizeof path, dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (st.st_mode & S_IFDIR) { load_src(path); continue; }
        size_t l = strlen(e->d_name);
        if (l < 3 || (strcmp(e->d_name + l - 2, ".c") && strcmp(e->d_name + l - 2, ".h"))) continue;
        size_t n = 0;
        char *b = slurp(path, &n);
        if (!b) continue;
        char *nb = (char *)realloc(g_srcblob, g_srcblob_n + n + 2);
        if (!nb) { free(b); continue; }
        g_srcblob = nb;
        memcpy(g_srcblob + g_srcblob_n, b, n);
        g_srcblob_n += n;
        g_srcblob[g_srcblob_n++] = 10;
        free(b);
    }
    closedir(d);
}

static int defined_in_src(const char *name) {
    if (!g_srcblob) return 0;
    size_t nl = strlen(name);
    const char *p = g_srcblob;
    while ((p = strstr(p, name)) != NULL) {
        /* Suffix matching, same rule as the binary: the port prefixes its python name, so
         * `bedrock_fast_mode_overrides` lives in `bedtier_bedrock_fast_mode_overrides`. */
        int left_ok = 1;
        const char *after = p + nl;
        int right_ok = *after == '(';
        if (left_ok && right_ok) return 1;
        p = after;
    }
    return 0;
}

static int cmp_row(const void *a, const void *b) {
    return strcmp(((const row_t *)a)->area, ((const row_t *)b)->area);
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) g_limit = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--why")) g_why = 1;
        else { fprintf(stderr, "usage: %s [--repo DIR] [--limit N]\n", argv[0]); return 2; }
    }

    char exe[MAXPATH];
    path_join(exe, sizeof exe, g_repo, "slermes.exe");
    size_t exe_len = 0;
    char *img = slurp(exe, &exe_len);
    if (!img) {
        printf("no slermes.exe -- build it first (make -j8 slermes)\n");
        return 2;
    }

    g_tab = (ent_t *)calloc(TABLE, sizeof(ent_t));
    if (!g_tab) { fprintf(stderr, "out of memory\n"); return 1; }

    long nwords = 0;
    for (size_t i = 0; i < exe_len; ) {
        unsigned char c = (unsigned char)img[i];
        int start = (c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'));
        if (!start) { i++; continue; }
        size_t j = i + 1;
        while (j < exe_len) {
            unsigned char d = (unsigned char)img[j];
            if (d == '_' || (d >= 'A' && d <= 'Z') || (d >= 'a' && d <= 'z') || (d >= '0' && d <= '9')) j++;
            else break;
        }
        size_t wl = j - i;
        if (wl >= 6) {
            nwords++;
            size_t cap = wl < SUFLEN ? wl : SUFLEN;
            for (size_t cut = 0; cut < cap; cut++) {
                const char *s = lstrip_underscore(img + i + cut);
                size_t sn = wl - cut - (size_t)(s - (img + i + cut));
                if (sn > SUFLEN) sn = SUFLEN;
                suffix_add(s, sn);
            }
        }
        i = j;
    }
    free(img);
    printf("identifiers in slermes.exe: %ld\n", nwords);

    char fix[MAXPATH];
    path_join(fix, sizeof fix, g_repo, "tests/fixtures");
    DIR *d = opendir(fix);
    if (!d) { fprintf(stderr, "cannot open %s\n", fix); return 2; }
    g_rows = (row_t *)calloc(MAXAREAS, sizeof(row_t));
    int nrows = 0, present = 0, no_fn = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && nrows < MAXAREAS) {
        size_t l = strlen(e->d_name);
        if (l <= 6 || strcmp(e->d_name + l - 6, ".jsonl") != 0) continue;

        char path[MAXPATH];
        path_join(path, sizeof path, fix, e->d_name);
        char *text = slurp(path, NULL);
        if (!text) continue;

        row_t row;
        memset(&row, 0, sizeof row);
        snprintf(row.area, sizeof row.area, "%.*s", (int)(l - 6), e->d_name);

        int lineno = 0;
        char *save = text;
        while (*save && lineno < 400) {
            char *line = save;
            char *nl = strchr(save, '\n');
            if (nl) { *nl = 0; save = nl + 1; } else save += strlen(save);
            lineno++;
            char *p = line;
            while (*p && isspace((unsigned char)*p)) p++;
            if (!*p) continue;
            wc_node *rec = wc_json_parse_whole(p);
            if (!rec) continue;                    /* the null/!dict lines the python died on */
            if (rec->type != 0) { wc_json_free(rec); continue; }
            for (int i = 0; i < rec->n; i++) {
                const char *k = rec->pairs[i].key;
                if (strcmp(k, "fn") && strcmp(k, "func") && strcmp(k, "function") && strcmp(k, "method")) continue;
                wc_node *v = rec->pairs[i].val;
                if (!v || v->type != 2 || !v->raw || !v->raw[0]) continue;
                const char *last = strrchr(v->raw, '.');
                const char *nm = last ? last + 1 : v->raw;
                int dup = 0;
                for (int a = 0; a < row.n; a++) if (!strcmp(row.fns[a], nm)) { dup = 1; break; }
                if (!dup && row.n < MAXFNS) snprintf(row.fns[row.n++], 96, "%s", nm);
            }
            wc_json_free(rec);
        }
        free(text);

        if (!row.n) { no_fn++; continue; }

        int hit = 0;
        for (int a = 0; a < row.n; a++) {
            const char *nm = lstrip_underscore(row.fns[a]);
            if (suffix_has(nm, strlen(nm))) { hit = 1; break; }
        }
        if (hit) { present++; continue; }
        g_rows[nrows++] = row;
    }
    closedir(d);

    if (g_why) {
        char srcdir[MAXPATH];
        path_join(srcdir, sizeof srcdir, g_repo, "src");
        load_src(srcdir);
    }
    qsort(g_rows, (size_t)nrows, sizeof(row_t), cmp_row);
    int shown = (g_limit && g_limit < nrows) ? g_limit : nrows;
    for (int i = 0; i < shown; i++) {
        printf("NOT IN BINARY  %-46s ", g_rows[i].area);
        for (int k = 0; k < g_rows[i].n && k < 3; k++) printf("%s%s", k ? ", " : "", g_rows[i].fns[k]);
        if (g_why) {
            int def = 0;
            for (int k = 0; k < g_rows[i].n; k++)
                if (defined_in_src(lstrip_underscore(g_rows[i].fns[k]))) { def = 1; break; }
            printf("   [%s]", def ? "C port exists, nothing calls it" : "no C body found");
        }
        printf("\n");
    }
    printf("\n%d area(s) name at least one function the product ships\n", present);
    printf("%d area(s) name functions absent from slermes.exe\n", nrows);
    printf("%d area(s) name no function at all (constants / table dumps)\n", no_fn);
    return 0;
}
