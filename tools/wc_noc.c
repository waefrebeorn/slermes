/* wc_noc.c -- headers that declare functions nothing defines.
 *
 * Replaces tests/watercup/audit_noc_headers.py. There are ~1,900 include/noc_*.h files and no
 * matching .c for most of them. A header is not a port: if nothing in the tree defines its
 * prototypes (and they are not static inline, and no #define supplies a body), every one is API
 * surface that cannot link -- DEAD_PATH dressed as work, and because headers compile, nothing
 * complains.
 *
 * The symbol index is build/.dupes_symbols.json, which records every object's defined symbols as
 * {"<obj>": {"d": [[name, kind], ...]}}, so this needs no nm pass over 10,000 objects.
 *
 * Usage: wc_noc [--repo DIR]
 * Exit 0 always; the list is the product.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_noc.exe tools/wc_noc.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAXPATH 4096
#define MAXROWS 4096
#define NAMELEN 128
#define TABLE (1u << 18)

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

/* ------------------------------------------------------------ name set */

typedef struct { char name[NAMELEN]; unsigned char used; } sym_t;

static sym_t *g_tab;
static long g_nsyms;

static unsigned hash_str(const char *s) {
    unsigned h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

static void sym_add(const char *name, size_t len) {
    if (!len || len >= NAMELEN) return;
    char tmp[NAMELEN];
    memcpy(tmp, name, len);
    tmp[len] = 0;
    unsigned h = hash_str(tmp) & (TABLE - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        sym_t *e = &g_tab[(h + probe) & (TABLE - 1)];
        if (!e->used) {
            memcpy(e->name, tmp, len + 1);
            e->used = 1;
            g_nsyms++;
            return;
        }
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

/* --------------------------------------------- .dupes_symbols.json ("d") */

static void load_index(const char *path) {
    size_t len = 0;
    char *text = slurp(path, &len);
    if (!text) { fprintf(stderr, "no symbol index at %s\n", path); return; }
    const char *p = text;
    while ((p = strstr(p, "\"d\"")) != NULL) {
        p += 3;
        while (*p && *p != '[') p++;
        if (!*p) break;
        p++;
        while (*p && *p != ']') {
            while (*p && *p != '[' && *p != ']') p++;
            if (*p != '[') break;
            p++;
            while (*p && isspace((unsigned char)*p)) p++;
            if (*p != '"') { while (*p && *p != ']') p++; continue; }
            p++;
            const char *s = p;
            while (*p && *p != '"') p++;
            sym_add(s, (size_t)(p - s));
            while (*p && *p != ']') p++;
            if (*p == ']') p++;
        }
    }
    free(text);
}

/* ------------------------------------------------------- header scanning */

static int is_ident_start(unsigned char c) { return isalpha(c) || c == '_'; }
static int is_ident(unsigned char c) { return isalnum(c) || c == '_'; }
static int not_a_func(const char *n) {
    static const char *bad[] = { "if", "for", "while", "switch", "return", "sizeof", 0 };
    for (int i = 0; bad[i]; i++) if (strcmp(n, bad[i]) == 0) return 1;
    return 0;
}

/* collect `static inline <...> name(` names */
static void collect_inline(const char *src, sym_t *tab, long *count) {
    (void)tab; (void)count;
    const char *p = src;
    while ((p = strstr(p, "static")) != NULL) {
        const char *q = p + 6;
        while (*q == ' ' || *q == '\t') q++;
        if (strncmp(q, "inline", 6) != 0) { p = q; continue; }
        q += 6;
        /* the name is the identifier immediately before the first '(' , within 200 chars */
        const char *lp = strchr(q, '(');
        if (!lp || lp - q > 200) { p = q; continue; }
        const char *e = lp;
        while (e > q && (isspace((unsigned char)e[-1]))) e--;
        const char *s = e;
        while (s > q && is_ident((unsigned char)s[-1])) s--;
        if (s < e && e - s < NAMELEN) sym_add(s, (size_t)(e - s));
        p = lp;
    }
}

typedef struct {
    char hdr[NAMELEN];
    int ndecl;
    int ndead;
    char dead[6][NAMELEN];
    int nshown;
} row_t;

static row_t g_rows[MAXROWS];
static int g_nrows;

static int cmp_row(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    if (x->ndead != y->ndead) return y->ndead - x->ndead;
    if (x->ndecl != y->ndecl) return y->ndecl - x->ndecl;
    return -strcmp(x->hdr, y->hdr);          /* Python's reverse sort on the tuple */
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else { fprintf(stderr, "usage: %s [--repo DIR]\n", argv[0]); return 2; }
    }

    g_tab = (sym_t *)calloc(TABLE, sizeof(sym_t));
    if (!g_tab) { fprintf(stderr, "out of memory\n"); return 1; }

    char index[MAXPATH], include[MAXPATH];
    path_join(index, sizeof index, g_repo, "build/.dupes_symbols.json");
    path_join(include, sizeof include, g_repo, "include");
    load_index(index);

    DIR *d = opendir(include);
    if (!d) { fprintf(stderr, "cannot open %s\n", include); return 2; }

    char **names = (char **)calloc(8192, sizeof(char *));
    int nn = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && nn < 8192) {
        const char *nm = e->d_name;
        size_t l = strlen(nm);
        if (l > 4 && strncmp(nm, "noc_", 4) == 0 && strcmp(nm + l - 2, ".h") == 0)
            names[nn++] = strdup(nm);
    }
    closedir(d);

    long total_decl = 0, total_dead = 0;
    for (int f = 0; f < nn; f++) {
        char path[MAXPATH];
        path_join(path, sizeof path, include, names[f]);
        size_t len = 0;
        char *src = slurp(path, &len);
        if (!src) continue;

        /* inline bodies count as defined */
        collect_inline(src, g_tab, &g_nsyms);

        row_t row;
        memset(&row, 0, sizeof row);
        snprintf(row.hdr, sizeof row.hdr, "%s", names[f]);

        /* prototypes: line start, type characters, name, '(', params without ';' or '{', ')', ';' */
        const char *p = src;
        while (*p) {
            const char *ls = p;
            const char *nl = strchr(p, '\n');
            p = nl ? nl + 1 : p + strlen(p);
            if (!is_ident_start((unsigned char)*ls)) continue;
            const char *q = ls;
            int saw_paren = 0;
            char name[NAMELEN];
            name[0] = 0;
            while (*q && *q != '\n') {
                if (*q == '(') { saw_paren = 1; break; }
                if (*q == ';' || *q == '{' || *q == '}') break;
                if (*q == ' ' && saw_paren) break;
                q++;
            }
            if (!saw_paren) continue;
            /* the identifier immediately before '(' */
            const char *e2 = q;
            while (e2 > ls && isspace((unsigned char)e2[-1])) e2--;
            const char *s2 = e2;
            while (s2 > ls && is_ident((unsigned char)s2[-1])) s2--;
            if (s2 == e2) continue;
            size_t nl2 = (size_t)(e2 - s2);
            if (nl2 >= NAMELEN) continue;
            memcpy(name, s2, nl2);
            name[nl2] = 0;
            /* params to ')' with no ';' or '{' inside -- newlines allowed, as the Python
             * regex's [^;{]* was; a prototype wrapped across lines is still a prototype. */
            const char *r = q + 1;
            while (*r && *r != ')' && *r != ';' && *r != '{' && *r != '}') r++;
            if (*r != ')') continue;
            r++;
            while (*r && isspace((unsigned char)*r)) r++;
            if (*r != ';') continue;
            if (not_a_func(name)) continue;

            row.ndecl++;
            if (!sym_has(name)) {
                /* #define NAME ... supplies a body */
                char pat[NAMELEN + 32];
                snprintf(pat, sizeof pat, "#define %s", name);
                char pat2[NAMELEN + 40];
                snprintf(pat2, sizeof pat2, "#  define %s", name);
                if (!strstr(src, pat) && !strstr(src, pat2)) {
                    row.ndead++;
                    if (row.nshown < 6) {
                        snprintf(row.dead[row.nshown], NAMELEN, "%s", name);
                        row.nshown++;
                    }
                }
            }
        }

        total_decl += row.ndecl;
        total_dead += row.ndead;
        if (row.ndead && g_nrows < MAXROWS) g_rows[g_nrows++] = row;
        free(src);
    }

    qsort(g_rows, (size_t)g_nrows, sizeof(row_t), cmp_row);
    int show = g_nrows < 40 ? g_nrows : 40;
    for (int i = 0; i < show; i++) {
        printf("%-44s %3d/%3d unresolved  ", g_rows[i].hdr, g_rows[i].ndead, g_rows[i].ndecl);
        for (int k = 0; k < g_rows[i].nshown && k < 4; k++)
            printf("%s%s", k ? ", " : "", g_rows[i].dead[k]);
        printf("\n");
    }
    printf("\n%d header(s) with unresolved declarations; %ld of %ld prototypes have no definition\n",
           g_nrows, total_dead, total_decl);
    if (g_nrows > 40) printf("(showing the 40 worst of %d)\n", g_nrows);
    return 0;
}
