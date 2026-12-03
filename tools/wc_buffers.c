/* wc_buffers.c -- can each baked harness's stdin buffer hold its own fixture's longest line?
 *
 * Replaces tests/watercup/audit_harness_buffers.py. A harness that reads with
 * `fgets(line, sizeof line, stdin)` splits any case longer than `line`. The head fails
 * json_parse, the tail fails the '{' check, and the case simply vanishes -- the ledger then
 * reports `case count changed: N -> N-1`, which reads like fixture corruption and sends the
 * investigation to the fixture instead of the harness. 2,045 harnesses were once in that state.
 *
 * Buffers differ per harness (4 KB .. 1 MB) and a fixture can grow later, so this is a per-area
 * fact and not a one-time cleanup: headroom = buffer - longest fixture line.
 *
 * Usage:
 *   wc_buffers [--repo DIR] [--limit N]      report; exit 1 if any harness truncates today
 * Thin margins are printed as warnings (a fixture edit will make them real), not as failures.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_buffers.exe tools/wc_buffers.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAXPATH 4096
#define MAXROWS 16384
#define WARN_HEADROOM 2048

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

/* `char line[EXPR]` -- returns EXPR as text (trimmed) or NULL. */
static const char *find_line_buffer(const char *src, size_t *len) {
    const char *p = src;
    while ((p = strstr(p, "char")) != NULL) {
        const char *q = p + 4;
        if (q > src && q[-1] != '\0' && (isalnum((unsigned char)p[-1]) || p[-1] == '_')) {
            p = q;
            continue;
        }
        while (*q && isspace((unsigned char)*q)) q++;
        if (strncmp(q, "line", 4) != 0 ||
            (isalnum((unsigned char)q[4]) || q[4] == '_')) {
            p = q;
            continue;
        }
        q += 4;
        while (*q && isspace((unsigned char)*q)) q++;
        if (*q != '[') { p = q; continue; }
        const char *e = q;
        while (*e && *e != ']') e++;
        if (!*e) return NULL;
        /* the expression may not contain a ';' (it is an array bound, not a statement) */
        for (const char *k = q + 1; k < e; k++)
            if (*k == ';') return NULL;
        *len = (size_t)(e - q - 1);
        return q + 1;
    }
    return NULL;
}

/* Python: `1 << N`, or plain digits; anything else (a named constant) cannot be evaluated
 * textually and is skipped rather than guessed. Returns 0 for "cannot tell". */
static long buffer_size(const char *expr, size_t n) {
    size_t a = 0, b = n;
    while (a < b && isspace((unsigned char)expr[a])) a++;
    while (b > a && isspace((unsigned char)expr[b - 1])) b--;
    if (a == b) return 0;
    if (expr[a] == '1') {
        size_t i = a + 1;
        while (i < b && isspace((unsigned char)expr[i])) i++;
        if (i + 1 < b && expr[i] == '<' && expr[i + 1] == '<') {
            i += 2;
            while (i < b && isspace((unsigned char)expr[i])) i++;
            long v = 0;
            int digits = 0;
            while (i < b && isdigit((unsigned char)expr[i])) { v = v * 10 + (expr[i] - '0'); digits++; i++; }
            while (i < b && isspace((unsigned char)expr[i])) i++;
            if (!digits || i != b || v > 40) return 0;
            return 1L << v;
        }
    }
    for (size_t i = a; i < b; i++)
        if (!isdigit((unsigned char)expr[i])) return 0;
    return strtol(expr + a, NULL, 10);
}

typedef struct {
    long headroom;
    long size;
    long longest;
    char area[256];
} row_t;

static row_t g_rows[MAXROWS];
static int g_nrows;

typedef struct {
    char area[256];
    long size;
    long longest;
} trunc_t;

static trunc_t g_trunc[4096];
static int g_ntrunc;

static int cmp_row(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    if (x->headroom < y->headroom) return -1;
    if (x->headroom > y->headroom) return 1;
    return strcmp(x->area, y->area);
}

static int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

int main(int argc, char **argv) {
    int limit = 6;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) limit = atoi(argv[++i]);
        else {
            fprintf(stderr, "usage: %s [--repo DIR] [--limit N]\n", argv[0]);
            return 2;
        }
    }

    char tests[MAXPATH], fixtures[MAXPATH];
    path_join(tests, sizeof tests, g_repo, "tests");
    path_join(fixtures, sizeof fixtures, tests, "fixtures");

    DIR *d = opendir(tests);
    if (!d) { fprintf(stderr, "cannot open %s\n", tests); return 2; }
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        const char *nm = e->d_name;
        size_t l = strlen(nm);
        if (l <= 9) continue;
        if (strncmp(nm, "t_port_", 7) != 0) continue;
        if (strcmp(nm + l - 2, ".c") != 0) continue;

        char area[256];
        size_t al = l - 7 - 2;
        if (al >= sizeof area) continue;
        memcpy(area, nm + 7, al);
        area[al] = 0;

        char fx[MAXPATH], fname[300];
        snprintf(fname, sizeof fname, "%s.jsonl", area);
        path_join(fx, sizeof fx, fixtures, fname);
        if (!file_exists(fx)) continue;

        char hp[MAXPATH];
        path_join(hp, sizeof hp, tests, nm);
        char *txt = slurp(hp, NULL);
        if (!txt) continue;
        if (!strstr(txt, "fgets")) { free(txt); continue; }   /* getline: unbounded */

        size_t explen = 0;
        const char *expr = find_line_buffer(txt, &explen);
        if (!expr) { free(txt); continue; }
        char ebuf[128];
        size_t en = explen < sizeof ebuf - 1 ? explen : sizeof ebuf - 1;
        memcpy(ebuf, expr, en);
        ebuf[en] = 0;
        long size = buffer_size(ebuf, en);
        free(txt);
        if (size <= 0) continue;                              /* named constant: cannot tell */

        size_t flen = 0;
        char *fx_text = slurp(fx, &flen);
        if (!fx_text) continue;
        long longest = 0, run = 0;
        for (size_t i = 0; i < flen; i++) {
            if (fx_text[i] == '\n') { if (run > longest) longest = run; run = 0; }
            else run++;
        }
        if (run > longest) longest = run;
        free(fx_text);

        if (g_nrows < MAXROWS) {
            row_t *r = &g_rows[g_nrows++];
            r->headroom = size - longest;
            r->size = size;
            r->longest = longest;
            snprintf(r->area, sizeof r->area, "%s", area);
        }
        if (longest >= size && g_ntrunc < 4096) {
            trunc_t *t = &g_trunc[g_ntrunc++];
            snprintf(t->area, sizeof t->area, "%s", area);
            t->size = size;
            t->longest = longest;
        }
    }
    closedir(d);

    printf("harnesses with fgets+literal buffer: %d\n", g_nrows);
    printf("TRUNCATING now: %d\n", g_ntrunc);
    for (int i = 0; i < g_ntrunc; i++)
        printf("  %s: buffer=%ld longest_line=%ld  -- cases are being lost\n",
               g_trunc[i].area, g_trunc[i].size, g_trunc[i].longest);

    qsort(g_rows, (size_t)g_nrows, sizeof(row_t), cmp_row);
    int thin = 0;
    for (int i = 0; i < g_nrows; i++)
        if (g_rows[i].headroom > 0 && g_rows[i].headroom < WARN_HEADROOM) thin++;
    printf("thin margins (< %d bytes): %d\n", WARN_HEADROOM, thin);
    int shown = 0;
    for (int i = 0; i < g_nrows && shown < limit; i++) {
        if (g_rows[i].headroom <= 0 || g_rows[i].headroom >= WARN_HEADROOM) continue;
        printf("  %s: headroom=%ld (buffer=%ld, longest=%ld)\n",
               g_rows[i].area, g_rows[i].headroom, g_rows[i].size, g_rows[i].longest);
        shown++;
    }
    return g_ntrunc ? 1 : 0;
}
