/* wc_stub_shadow.c -- does any baked area link a STUB for a symbol the tree really defines?
 *
 * Replaces tests/watercup/audit_stub_shadow.py. The Python version ran `nm.exe -g` once per
 * object file (thousands of process spawns); this reads the COFF symbol table straight out of
 * each object, which is what nm was doing anyway.
 *
 * The failure it catches: bake stubs only symbols no shipped object defines, but a cached stub
 * list can name a symbol the real object has since gained. A stub returns 0 and writes nothing,
 * so the harness prints stack garbage while the oracle reports zero mismatches -- a green that
 * means nothing.
 *
 * The link record (.testbin/bake_all/_objcache/<area>.json, key "stubs") is the truth, not the
 * stale .testbin/bake_all/<area>_stubs.c text that survives a rebuild.
 *
 * Usage:
 *   wc_stub_shadow [--repo DIR] [--quiet]
 * Exit 1 when any area links a stub for a defined symbol, 2 when no object cache exists.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_stub_shadow.exe tools/wc_stub_shadow.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAXPATH 4096
#define NAMELEN 128
#define TABLE (1u << 20)

static const char *g_repo = ".";
static int g_quiet = 0;

/* --------------------------------------------------------------- files */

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

/* ---------------------------------------------------------- symbol table */

typedef struct {
    char name[NAMELEN];
    char file[MAXPATH];
    unsigned char used;
} sym_t;

static sym_t *g_tab;
static long g_nsyms;

static unsigned hash_str(const char *s) {
    unsigned h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

static void sym_add(const char *name, const char *file) {
    if (!name[0] || strlen(name) >= NAMELEN) return;
    unsigned h = hash_str(name) & (TABLE - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        sym_t *e = &g_tab[(h + probe) & (TABLE - 1)];
        if (!e->used) {
            strcpy(e->name, name);
            snprintf(e->file, MAXPATH, "%s", file);
            e->used = 1;
            g_nsyms++;
            return;
        }
        if (strcmp(e->name, name) == 0) return;   /* first definition wins, like the Python */
    }
}

static const sym_t *sym_get(const char *name) {
    unsigned h = hash_str(name) & (TABLE - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        const sym_t *e = &g_tab[(h + probe) & (TABLE - 1)];
        if (!e->used) return NULL;
        if (strcmp(e->name, name) == 0) return e;
    }
    return NULL;
}

/* ------------------------------------------------------------ COFF read */

static unsigned rd16(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }
static unsigned rd32(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}

/* Defined external symbols only: storage class EXTERNAL(2) or WEAK_EXTERNAL(105) with a real
 * section. That is exactly the `T D B R W` set nm -g --defined-only reports. */
static void coff_defs(const char *path) {
    size_t len = 0;
    unsigned char *buf = (unsigned char *)slurp(path, &len);
    if (!buf) return;
    if (len < 20) { free(buf); return; }
    unsigned nsects = rd16(buf + 2);
    unsigned symptr = rd32(buf + 8);
    unsigned nsym = rd32(buf + 12);
    unsigned optsz = rd16(buf + 16);
    if (!symptr || !nsym) { free(buf); return; }
    size_t secbase = 20 + optsz;
    size_t strbase = (size_t)symptr + (size_t)nsym * 18;
    if (secbase + (size_t)nsects * 40 > len || symptr >= len) { free(buf); return; }

    unsigned char *sec_attr = (unsigned char *)calloc(nsects ? nsects : 1, 1);
    if (!sec_attr) { free(buf); return; }

    for (size_t i = 0; i < nsym; i++) {
        unsigned char *s = buf + symptr + i * 18;
        if ((size_t)(s - buf) + 18 > len) break;
        unsigned char naux = s[17];
        unsigned char storage = s[16];
        short sect = (short)(rd16(s + 12) & 0xffff);
        if ((storage != 2 && storage != 105) || sect <= 0 || sect > (short)nsects) {
            i += naux;
            continue;
        }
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
        sym_add(name, path);
        i += naux;
    }
    free(sec_attr);
    free(buf);
}

static int skip_dir(const char *n) {
    static const char *bad[] = { "tests", "build", "node_modules", ".git", ".ccache",
        ".slermes", ".testbin", "__pycache__", 0 };
    for (int i = 0; bad[i]; i++) if (strcmp(n, bad[i]) == 0) return 1;
    return 0;
}

static void walk_objects(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[MAXPATH];
        path_join(path, sizeof path, dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) { if (!skip_dir(e->d_name)) walk_objects(path); continue; }
        size_t l = strlen(e->d_name);
        if (l > 2 && strcmp(e->d_name + l - 2, ".o") == 0) coff_defs(path);
    }
    closedir(d);
}

/* ------------------------------------------------------------- objcache */

/* Read the "stubs" array of one _objcache record. Returns the number of names copied. */
static int read_stub_list(const char *json, char names[][NAMELEN], int cap) {
    const char *p = strstr(json, "\"stubs\"");
    if (!p) return 0;
    p = strchr(p, '[');
    if (!p) return 0;
    int n = 0;
    p++;
    while (*p && *p != ']') {
        while (*p && *p != '"' && *p != ']') p++;
        if (*p != '"') break;
        p++;
        size_t k = 0;
        char tmp[NAMELEN];
        while (*p && *p != '"') {
            if (*p == 92 && p[1]) p++;          /* escaped character: take it literally */
            if (k + 1 < NAMELEN) tmp[k++] = *p;
            p++;
        }
        tmp[k] = 0;
        if (*p == '"') p++;
        if (n < cap && k > 0) { snprintf(names[n], NAMELEN, "%s", tmp); n++; }
    }
    return n;
}

static int cmp_str(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--quiet")) g_quiet = 1;
        else {
            fprintf(stderr, "usage: %s [--repo DIR] [--quiet]\n", argv[0]);
            return 2;
        }
    }

    char cache[MAXPATH], src[MAXPATH], lib[MAXPATH];
    path_join(cache, sizeof cache, g_repo, ".testbin/bake_all/_objcache");
    struct stat st;
    if (stat(cache, &st) != 0) {
        printf("no object cache yet: run a wave first\n");
        return 2;
    }

    g_tab = (sym_t *)calloc(TABLE, sizeof(sym_t));
    if (!g_tab) { fprintf(stderr, "out of memory\n"); return 1; }
    path_join(src, sizeof src, g_repo, "src");
    path_join(lib, sizeof lib, g_repo, "lib");
    walk_objects(src);
    walk_objects(lib);
    if (!g_quiet) printf("indexed %ld defined symbols\n", g_nsyms);

    DIR *d = opendir(cache);
    if (!d) { fprintf(stderr, "cannot open %s\n", cache); return 1; }
    char **files = (char **)calloc(8192, sizeof(char *));
    int nf = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && nf < 8192) {
        size_t l = strlen(e->d_name);
        if (l > 5 && strcmp(e->d_name + l - 5, ".json") == 0) files[nf++] = strdup(e->d_name);
    }
    closedir(d);
    qsort(files, (size_t)nf, sizeof(char *), cmp_str);

    int hits = 0;
    for (int i = 0; i < nf; i++) {
        char path[MAXPATH];
        path_join(path, sizeof path, cache, files[i]);
        char *json = slurp(path, NULL);
        if (!json) continue;
        char names[256][NAMELEN];
        int n = read_stub_list(json, names, 256);
        const char *shadow[8];
        char shadow_files[8][MAXPATH];
        int nshadow = 0;
        for (int k = 0; k < n; k++) {
            const sym_t *s = sym_get(names[k]);
            if (!s) continue;
            if (nshadow < 8) {
                shadow[nshadow] = names[k];
                snprintf(shadow_files[nshadow], MAXPATH, "%s", s->file);
                nshadow++;
            }
        }
        if (nshadow) {
            hits++;
            if (!g_quiet) {
                printf("SHADOWED %.*s: links stubs for [", (int)(strlen(files[i]) - 5), files[i]);
                for (int k = 0; k < nshadow && k < 4; k++)
                    printf("%s'%s'", k ? ", " : "", shadow[k]);
                printf("], defined by [");
                for (int k = 0; k < nshadow && k < 2; k++)
                    printf("%s'%s'", k ? ", " : "", shadow_files[k]);
                printf("]\n");
            }
        }
        free(json);
    }

    printf("\n%d area(s) link a stub for a symbol the tree defines\n", hits);
    return hits ? 1 : 0;
}
