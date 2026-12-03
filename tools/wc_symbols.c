/* wc_symbols.c -- symbols the index says an object defines, but the object does not.
 *
 * Replaces tests/watercup/audit_object_symbols.py, whose verdict on this tree is "STALE
 * lib\libdb\sqlite3.c: 1337 defined-but-absent" -- a misdiagnosis. Most of those names are inside
 * #ifdef blocks (`corruptPageError` lives under #ifdef SQLITE_DEBUG), so a release build cannot
 * contain them and no rebuild would ever add them. Chasing that report means rebuilding a 9 MB
 * amalgamation to fix nothing.
 *
 * The two causes are distinguishable and this tool separates them:
 *
 *   STALE    the .c is newer than the .o -- rebuild it, the object predates its source
 *   ABSENT   the object is current, so the missing names come from conditional compilation
 *            (#ifdef SQLITE_DEBUG, SQLITE_TEST, ...) or from a pruned build; nothing to rebuild
 *
 * Uses the same COFF reader as wc_stub_shadow (storage class EXTERNAL 2 / WEAK_EXTERNAL 105 with a
 * real section = the `nm -g --defined-only` set).
 *
 * Usage: wc_symbols [--repo DIR] [--limit N] [--only SUBSTR]
 * Exit 0 always; the numbers are the product.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_symbols.exe tools/wc_symbols.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#include "wc_json.h"

#define MAXPATH 4096
#define NAMELEN 128
#define TABLE (1u << 16)
#define MAXROWS 64

static const char *g_repo = ".";
static const char *g_only = NULL;
static int g_limit = 20;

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

/* --------------------------------------------------------------- symbol set */

typedef struct { char name[NAMELEN]; unsigned char used; } sym_t;
static sym_t *g_tab;

static unsigned hash_str(const char *s) {
    unsigned h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

static void sym_clear(void) { memset(g_tab, 0, sizeof(sym_t) * TABLE); }

static void sym_add(const char *name, size_t len) {
    if (!len || len >= NAMELEN) return;
    char tmp[NAMELEN];
    memcpy(tmp, name, len);
    tmp[len] = 0;
    unsigned h = hash_str(tmp) & (TABLE - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        sym_t *e = &g_tab[(h + probe) & (TABLE - 1)];
        if (!e->used) { memcpy(e->name, tmp, len + 1); e->used = 1; return; }
        if (strlen(e->name) == len && strncmp(e->name, tmp, len) == 0) return;
    }
}

static int sym_has(const char *name) {
    unsigned h = hash_str(name) & (TABLE - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        const sym_t *e = &g_tab[(h + probe) & (TABLE - 1)];
        if (!e->used) return 0;
        if (strcmp(e->name, name) == 0) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------- COFF reader */

static unsigned rd16(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }
static unsigned rd32(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}

static int coff_load(const char *path) {
    size_t len = 0;
    unsigned char *buf = (unsigned char *)slurp(path, &len);
    if (!buf) return -1;
    if (len < 20) { free(buf); return -1; }
    unsigned nsects = rd16(buf + 2);
    unsigned symptr = rd32(buf + 8);
    unsigned nsym = rd32(buf + 12);
    unsigned optsz = rd16(buf + 16);
    if (!symptr || !nsym || symptr >= len) { free(buf); return -1; }
    size_t strbase = (size_t)symptr + (size_t)nsym * 18;

    sym_clear();
    for (size_t i = 0; i < nsym; i++) {
        unsigned char *s = buf + symptr + i * 18;
        if ((size_t)(s - buf) + 18 > len) break;
        unsigned char naux = s[17];
        unsigned char storage = s[16];
        short sect = (short)(rd16(s + 12) & 0xffff);
        if ((storage != 2 && storage != 105) || sect <= 0 || sect > (short)nsects) { i += naux; continue; }
        char name[NAMELEN];
        if (rd32(s) == 0) {
            unsigned off = rd32(s + 4);
            size_t p = strbase + off;
            if (p >= len) { i += naux; continue; }
            size_t k = 0;
            while (p + k < len && buf[p + k] && k + 1 < NAMELEN) { name[k] = (char)buf[p + k]; k++; }
            name[k] = 0;
        } else {
            size_t k = 0;
            while (k < 8 && s[k] && k + 1 < NAMELEN) { name[k] = (char)s[k]; k++; }
            name[k] = 0;
        }
        sym_add(name, strlen(name));
        i += naux;
    }
    free(buf);
    return 0;
}

/* ------------------------------------------------------------ index ("d") */

typedef struct {
    char obj[MAXPATH];
    int n;
    int absent;
    int cap;
    char **names;
    char sample[3][NAMELEN];
    int nsample;
    const char *why;
} row_t;

static row_t g_rows[MAXROWS * 400];
static int g_nrows;

/* Walk the index with tools/wc_json.h rather than a hand scanner: the first attempt scanned for
 * "d" and harvested names out of the neighbouring "u" (undefined) array, which then read as 455
 * absent symbols that were never in the index at all. */
static void index_walk(const char *text) {
    wc_node *root = wc_json_parse_whole(text);
    if (!root || root->type != 0) { if (root) wc_json_free(root); return; }
    for (int i = 0; i < root->n; i++) {
        const char *key = root->pairs[i].key;
        size_t klen = strlen(key);
        if (klen < 3 || strncmp(key + klen - 2, ".o", 2) != 0) continue;
        wc_node *obj = root->pairs[i].val;
        if (!obj || obj->type != 0) continue;
        wc_node *d = NULL;
        for (int k = 0; k < obj->n; k++)
            if (strcmp(obj->pairs[k].key, "d") == 0) { d = obj->pairs[k].val; break; }
        if (!d || d->type != 1 || !d->n) continue;

        row_t row;
        memset(&row, 0, sizeof row);
        if (klen >= MAXPATH) continue;
        memcpy(row.obj, key, klen);
        row.obj[klen] = 0;
        row.names = (char **)calloc((size_t)d->n, sizeof(char *));
        row.cap = d->n;
        for (int k = 0; k < d->n; k++) {
            wc_node *entry = d->items[k];
            if (!entry || entry->type != 1 || !entry->n) continue;
            wc_node *nm = entry->items[0];
            if (!nm || nm->type != 2 || !nm->raw || !nm->raw[0]) continue;
            row.names[row.n++] = strdup(nm->raw);
        }
        if (row.n && g_nrows < (int)(sizeof g_rows / sizeof g_rows[0])) g_rows[g_nrows++] = row;
        else free(row.names);
    }
    wc_json_free(root);
}

static int cmp_row(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    if (x->absent != y->absent) return y->absent - x->absent;
    return strcmp(x->obj, y->obj);
}

static int older_than(const char *src, const char *obj) {
    struct stat ss, os;
    if (stat(src, &ss) != 0 || stat(obj, &os) != 0) return 0;
    return ss.st_mtime > os.st_mtime;
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--only") && i + 1 < argc) g_only = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) g_limit = atoi(argv[++i]);
        else { fprintf(stderr, "usage: %s [--repo DIR] [--limit N] [--only SUBSTR]\n", argv[0]); return 2; }
    }

    g_tab = (sym_t *)calloc(TABLE, sizeof(sym_t));
    if (!g_tab) { fprintf(stderr, "out of memory\n"); return 1; }

    char index[MAXPATH];
    path_join(index, sizeof index, g_repo, "build/.dupes_symbols.json");
    size_t len = 0;
    char *text = slurp(index, &len);
    if (!text) { fprintf(stderr, "no symbol index at %s\n", index); return 2; }
    index_walk(text);
    free(text);

    long total_absent = 0, total_names = 0;
    int nstale = 0, nabsent = 0, nmissing = 0;
    for (int i = 0; i < g_nrows; i++) {
        row_t *r = &g_rows[i];
        char objpath[MAXPATH];
        snprintf(objpath, sizeof objpath, "%s/%s", g_repo, r->obj);
        for (char *p = objpath; *p; p++) if (*p == 92) *p = '/';

        if (g_only && !strstr(r->obj, g_only)) continue;
        if (coff_load(objpath) != 0) { nmissing++; r->why = "NO OBJECT"; continue; }
        for (int k = 0; k < r->n; k++) {
            total_names++;
            if (sym_has(r->names[k])) continue;
            r->absent++;
            total_absent++;
            if (r->nsample < 3) snprintf(r->sample[r->nsample++], NAMELEN, "%s", r->names[k]);
        }
        if (!r->absent) { r->why = ""; continue; }
        char srcpath[MAXPATH];
        snprintf(srcpath, sizeof srcpath, "%.*s.c", (int)(strlen(objpath) - 2), objpath);
        if (older_than(srcpath, objpath)) { r->why = "STALE"; nstale++; }
        else { r->why = "ABSENT"; nabsent++; }
    }

    qsort(g_rows, (size_t)g_nrows, sizeof(row_t), cmp_row);
    int shown = 0;
    for (int i = 0; i < g_nrows && shown < g_limit; i++) {
        row_t *r = &g_rows[i];
        if (!r->absent) continue;
        printf("%-56s %5d/%-5d %-9s %s%s%s\n", r->obj, r->absent, r->n, r->why,
               r->sample[0], r->nsample > 1 ? ", " : "", r->nsample > 1 ? r->sample[1] : "");
        shown++;
    }
    printf("\n%ld of %ld indexed symbol(s) absent from their object\n", total_absent, total_names);
    printf("%d object(s) STALE (source newer -- rebuild), %d ABSENT (current object: conditional "
           "compilation, nothing to rebuild), %d object(s) not found\n",
           nstale, nabsent, nmissing);
    return 0;
}
