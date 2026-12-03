/* wc_stale.c -- objects older than the source they were built from.
 *
 * Replaces tests/watercup/audit_stale_objects.py. bake_all_oracles links prebuilt objects, so
 * when src/x.c is edited and src/x.o is not rebuilt every harness that links it keeps grading
 * the OLD code while the tree shows the new source -- and a fix looks inert. Measured case:
 * port_update_pause_record.c (.c at 03:19, .o at 18:33 the day before), three bakes reporting
 * the old behaviour.
 *
 * The tree has no header-dependency tracking, so this only compares the .c/.o mtime pair; a
 * header edit is invisible to it.
 *
 * Usage: wc_stale [--repo DIR]
 * Exit 0 always; the list is the product, worst gap first.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_stale.exe tools/wc_stale.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAXPATH 4096
#define MAXROWS 200000

static const char *g_repo = ".";

typedef struct {
    double gap;
    char rel[MAXPATH];
} row_t;

static row_t *g_rows;
static int g_nrows, g_cap;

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

static void add_row(double gap, const char *rel) {
    if (g_nrows == g_cap) {
        g_cap = g_cap ? g_cap * 2 : 4096;
        g_rows = (row_t *)realloc(g_rows, sizeof(row_t) * (size_t)g_cap);
    }
    g_rows[g_nrows].gap = gap;
    snprintf(g_rows[g_nrows].rel, MAXPATH, "%s", rel);
    g_nrows++;
}

static int cmp_row(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    if (x->gap < y->gap) return 1;          /* worst gap first */
    if (x->gap > y->gap) return -1;
    return strcmp(x->rel, y->rel);
}

static void walk(const char *dir, const char *rel_prefix) {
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
        if (S_ISDIR(st.st_mode)) { walk(path, rel); continue; }

        size_t l = strlen(e->d_name);
        if (l <= 2 || strcmp(e->d_name + l - 2, ".o") != 0) continue;

        char src[MAXPATH], src_rel[MAXPATH];
        size_t pl = strlen(path);
        snprintf(src, sizeof src, "%.*s.c", (int)(pl - 2), path);   /* obj[:-2] + ".c" */
        size_t sl = strlen(rel);
        if (sl < 3) continue;
        snprintf(src_rel, sizeof src_rel, "%.*s.c", (int)(sl - 2), rel);
        struct stat ss;
        if (stat(src, &ss) != 0) continue;
        if (ss.st_mtime > st.st_mtime) {
            /* Python used st_mtime (float); second-resolution on this platform matches it. */
            add_row((double)(ss.st_mtime - st.st_mtime), src_rel);
        }
    }
    closedir(d);
}

/* Python's os.path.relpath prints backslashes on Windows. */
static void print_winpath(const char *p) {
    for (; *p; p++) putchar(*p == '/' ? (char)92 : *p);
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else { fprintf(stderr, "usage: %s [--repo DIR]\n", argv[0]); return 2; }
    }

    char root[MAXPATH];
    for (int r = 0; r < 2; r++) {
        const char *name = r == 0 ? "src" : "lib";
        path_join(root, sizeof root, g_repo, name);
        char prefix[MAXPATH];
        if (strcmp(g_repo, ".") == 0) snprintf(prefix, sizeof prefix, "%s", name);
        else snprintf(prefix, sizeof prefix, "%s/%s", g_repo, name);
        walk(root, prefix);
    }

    qsort(g_rows, (size_t)g_nrows, sizeof(row_t), cmp_row);

    printf("%-58s %11s\n", "source", "stale_by_s");
    for (int i = 0; i < g_nrows; i++) {
        char pad[64];
        snprintf(pad, sizeof pad, "%-58s", g_rows[i].rel);
        print_winpath(pad);
        printf(" %11.0f\n", g_rows[i].gap);
    }
    printf("\n%d object(s) older than their source; rebuild before trusting a verdict from them\n",
           g_nrows);
    return 0;
}
