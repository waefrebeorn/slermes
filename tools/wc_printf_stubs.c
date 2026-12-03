/* wc_printf_stubs.c -- functions that PRINT a description of Python's behaviour and return 0.
 *
 * Replaces tests/watercup/audit_descriptive_printf_stubs.py. src/agent/error_classifier.c once
 * shipped seven functions whose whole body was a printf naming the Python algorithm followed by
 * `return 0`. Each carried a PoP annotation, so a grep counted them as ported, and gates compared
 * that text against real Python behaviour and called the result coverage.
 *
 * The signal is not "contains printf" -- plenty of real ports print. It is a printf whose format
 * string talks ABOUT the behaviour (a priority order, an arrow chain, "N-step", "attached", ...)
 * rather than emitting a value, in a function shaped `int f(const char *arg)`.
 *
 * A census, not a gate: exit 0 always, and every hit must be confirmed by reading the body.
 *
 * Usage:
 *   wc_printf_stubs [--repo DIR] [--list]
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_printf_stubs.exe tools/wc_printf_stubs.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAXPATH 4096
#define MAXHITS 4096
#define NAMELEN 128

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

typedef struct {
    char path[MAXPATH];
    char name[NAMELEN];
    int bodylen;
    int printfs;
} hit_t;

static hit_t g_hits[MAXHITS];
static int g_nhits;

/* `int|void|char *  name ( [const] char * arg ) {` at a line start. */
static const char *match_sig(const char *p, char *name, size_t cap) {
    size_t skip;
    if (strncmp(p, "int ", 4) == 0) skip = 4;
    else if (strncmp(p, "void ", 5) == 0) skip = 5;
    else if (strncmp(p, "char *", 6) == 0) skip = 6;
    else return NULL;
    const char *q = p + skip;
    while (*q == ' ' || *q == '\t') q++;
    const char *ns = q;
    while (isalnum((unsigned char)*q) || *q == '_') q++;
    if (q == ns) return NULL;
    size_t nl = (size_t)(q - ns);
    if (nl >= cap) return NULL;
    while (*q == ' ' || *q == '\t') q++;
    if (*q != '(') return NULL;
    q++;
    while (*q == ' ' || *q == '\t') q++;
    if (strncmp(q, "const", 5) == 0 && (q[5] == ' ' || q[5] == '\t')) {
        q += 5;
        while (*q == ' ' || *q == '\t') q++;
    }
    if (strncmp(q, "char", 4) != 0) return NULL;
    q += 4;
    while (*q == ' ' || *q == '\t') q++;
    if (*q != '*') return NULL;
    q++;
    while (*q == ' ' || *q == '\t') q++;
    if (strncmp(q, "arg", 3) != 0) return NULL;
    q += 3;
    while (*q == ' ' || *q == '\t') q++;
    if (*q != ')') return NULL;
    q++;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    if (*q != '{') return NULL;
    memcpy(name, ns, nl);
    name[nl] = 0;
    return q + 1;
}

/* Does a printf format literal in `body` describe behaviour rather than a value? */
static int descriptive(const char *body, size_t n, int *printf_count) {
    int found = 0, count = 0;
    /* Python counted `body.count("printf")`, which also counts snprintf and fprintf. */
    for (size_t i = 0; i + 6 <= n; i++)
        if (strncmp(body + i, "printf", 6) == 0) count++;
    for (size_t i = 0; i + 7 < n; i++) {
        if (strncmp(body + i, "printf", 6) == 0) {
            const char *p = body + i + 6;
            while (*p == ' ' || *p == '\t') p++;
            if (*p != '(') continue;
            p++;
            while (*p == ' ' || *p == '\t') p++;
            if (*p != '"') continue;
            p++;
            const char *lit = p;
            while ((size_t)(p - body) < n && *p && *p != '"') {
                if (*p == 92 && p[1]) p++;      /* escaped character */
                p++;
            }
            size_t len = (size_t)(p - lit);
            /* the keyword set the Python regex used */
            char tmp[2048];
            size_t k = len < sizeof tmp - 1 ? len : sizeof tmp - 1;
            memcpy(tmp, lit, k);
            tmp[k] = 0;
            if (strstr(tmp, "priority") || strstr(tmp, "Python:") || strstr(tmp, "->") ||
                strstr(tmp, "switch") || strstr(tmp, "patterns") || strstr(tmp, "attached") ||
                strstr(tmp, "usage:")) found = 1;
            for (size_t j = 1; j + 5 < k; j++) {          /* \d-step */
                if (tmp[j] == '-' && strncmp(tmp + j + 1, "step", 4) == 0 &&
                    isdigit((unsigned char)tmp[j - 1])) found = 1;
            }
        }
    }
    if (printf_count) *printf_count = count;
    return found;
}

static void scan_file(const char *path, const char *rel) {
    size_t len = 0;
    char *text = slurp(path, &len);
    if (!text) return;
    for (size_t i = 0; i < len; i++) {
        if (i > 0 && text[i - 1] != '\n') continue;
        char name[NAMELEN];
        const char *body = match_sig(text + i, name, sizeof name);
        if (!body) continue;
        const char *end = strstr(body, "\n}");
        size_t blen = end ? (size_t)(end - body) : (len - (size_t)(body - text) < 900
                                                   ? len - (size_t)(body - text) : 900);
        int pcount = 0;
        if (!descriptive(body, blen, &pcount)) continue;
        /* Python read the file as UTF-8 text, so its len() counts CHARACTERS: an arrow is one
         * character and three bytes. Count codepoints, not bytes, or every body with a non-ASCII
         * character reads longer than the census it is being compared against. */
        size_t chars = 0;
        for (size_t k = 0; k < blen; k++)
            if (((unsigned char)body[k] & 0xC0) != 0x80) chars++;
        if (g_nhits >= MAXHITS) { free(text); return; }
        hit_t *h = &g_hits[g_nhits++];
        snprintf(h->path, sizeof h->path, "%s", rel);
        snprintf(h->name, sizeof h->name, "%s", name);
        h->bodylen = (int)chars;
        h->printfs = pcount;
    }
    free(text);
}

static void walk_sources(const char *dir, const char *rel_prefix) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[MAXPATH], rel[MAXPATH];
        path_join(path, sizeof path, dir, e->d_name);
        if (rel_prefix[0]) snprintf(rel, sizeof rel, "%s/%s", rel_prefix, e->d_name);
        else snprintf(rel, sizeof rel, "%s", e->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) { walk_sources(path, rel); continue; }
        size_t l = strlen(e->d_name);
        if (l > 2 && strcmp(e->d_name + l - 2, ".c") == 0) scan_file(path, rel);
    }
    closedir(d);
}

/* Python printed os.path.relpath(), which uses backslashes on Windows. Reproduce it so the
 * census can be diffed against the tool it replaced. */
static void print_winpath(const char *p) {
    for (; *p; p++) putchar(*p == '/' ? (char)92 : *p);
}

typedef struct { char path[MAXPATH]; int count; } filecount_t;

static int cmp_fc(const void *a, const void *b) {
    const filecount_t *x = (const filecount_t *)a, *y = (const filecount_t *)b;
    if (x->count != y->count) return y->count - x->count;
    return strcmp(x->path, y->path);
}

static int cmp_hit(const void *a, const void *b) {
    const hit_t *x = (const hit_t *)a, *y = (const hit_t *)b;
    int c = strcmp(x->path, y->path);
    if (c) return c;
    return strcmp(x->name, y->name);
}

int main(int argc, char **argv) {
    int list = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--list")) list = 1;
        else { fprintf(stderr, "usage: %s [--repo DIR] [--list]\n", argv[0]); return 2; }
    }

    char src[MAXPATH];
    path_join(src, sizeof src, g_repo, "src");
    char prefix[MAXPATH];
    if (strcmp(g_repo, ".") == 0) snprintf(prefix, sizeof prefix, "src");
    else snprintf(prefix, sizeof prefix, "%s/src", g_repo);
    walk_sources(src, prefix);

    filecount_t *fc = (filecount_t *)calloc((size_t)(g_nhits ? g_nhits : 1), sizeof(filecount_t));
    int nfc = 0;
    for (int i = 0; i < g_nhits; i++) {
        int found = 0;
        for (int k = 0; k < nfc; k++)
            if (strcmp(fc[k].path, g_hits[i].path) == 0) { fc[k].count++; found = 1; break; }
        if (!found) {
            snprintf(fc[nfc].path, sizeof fc[nfc].path, "%s", g_hits[i].path);
            fc[nfc].count = 1;
            nfc++;
        }
    }
    qsort(fc, (size_t)nfc, sizeof(filecount_t), cmp_fc);

    printf("descriptive-printf stubs: %d in %d file(s)\n", g_nhits, nfc);
    for (int i = 0; i < nfc; i++) {
        printf("  %3d  ", fc[i].count);
        print_winpath(fc[i].path);
        putchar('\n');
    }
    if (list) {
        qsort(g_hits, (size_t)g_nhits, sizeof(hit_t), cmp_hit);
        for (int i = 0; i < g_nhits; i++) {
            printf("    %-58s %5db  %d printf   ", g_hits[i].name, g_hits[i].bodylen,
                   g_hits[i].printfs);
            print_winpath(g_hits[i].path);
            putchar('\n');
        }
    }
    printf("\nEach hit must be confirmed by reading the body before its gates are relabelled -- a heuristic\n");
    printf("match is not proof. These are census numbers, NOT parity.\n");
    free(fc);
    return 0;
}
