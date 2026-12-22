/* wc_census.c -- C11 gate census for slermes.
 *
 * Replaces the Python census scripts (tools/parity_map.py, tools/parity_triage.py and the
 * throwaway ast scans) with one program that answers, for every watercup gate:
 *
 *   - is the harness still a sentinel, or does it call the port?
 *   - how many parameters does the port actually take, and does that match the fixture?
 *   - is the port body a stub (only (void)param; return "literal")?
 *
 * Usage:
 *   wc_census [--repo DIR] [--gates DIR] [--tsv FILE] [--top N] [--gate NAME]
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_census.exe tools/wc_census.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>

#define MAXPATH 4096
#define MAXGATES 40000
#define TLOTS (1u << 19)   /* symbol table slots */
#define NAMELEN 96

static const char *g_repo = ".";
static const char *g_prefix = NULL;

/* ------------------------------------------------------------------ files */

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
    buf[got] = '\0';
    if (out_len) *out_len = got;
    return buf;
}

static void path_join(char *dst, size_t cap, const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    if (cap == 0) return;
    if (la + lb + 2 > cap) {                 /* clamp rather than truncate silently */
        if (la + 2 > cap) la = cap > 2 ? cap - 2 : 0;
        if (la + lb + 1 > cap) lb = cap - la - 1;
    }
    memcpy(dst, a, la);
    dst[la] = '/';
    memcpy(dst + la + 1, b, lb);
    dst[la + 1 + lb] = 0;
}

/* -------------------------------------------------------- symbol table */

typedef struct {
    char name[NAMELEN];
    int file;
    int line;
    unsigned char used;
} sym_t;

static sym_t *g_sym;
static sym_t *g_py;          /* python defs: name -> arity in .line */
static char **g_files;       /* file names, owned */
static int g_nfiles, g_files_cap;
static int g_multi_arity;    /* defs of one name that disagree on arity */

static unsigned hash_str(const char *s) {
    unsigned h = 2166136261u;
    while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
    return h;
}

static void sym_insert(const char *name, int file, int line) {
    if (!name[0] || strlen(name) >= NAMELEN) return;
    unsigned h = hash_str(name) & (TLOTS - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        sym_t *e = &g_sym[(h + probe) & (TLOTS - 1)];
        if (!e->used) {
            snprintf(e->name, NAMELEN, "%s", name);
            e->file = file; e->line = line; e->used = 1;
            return;
        }
        if (strcmp(e->name, name) == 0) return;   /* first definition wins */
    }
}

static const sym_t *sym_find(const char *name) {
    unsigned h = hash_str(name) & (TLOTS - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        const sym_t *e = &g_sym[(h + probe) & (TLOTS - 1)];
        if (!e->used) return NULL;
        if (strcmp(e->name, name) == 0) return e;
    }
    return NULL;
}

/* Index every identifier that is immediately followed by '(' in one file. */
static void index_file(const char *path) {
    size_t len = 0;
    char *text = slurp(path, &len);
    if (!text) return;
    if (g_nfiles == g_files_cap) {
        g_files_cap = g_files_cap ? g_files_cap * 2 : 512;
        g_files = (char **)realloc(g_files, sizeof(char *) * (size_t)g_files_cap);
    }
    int fidx = g_nfiles;
    g_files[g_nfiles++] = strdup(path);

    int line = 1;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '\n') { line++; continue; }
        if (c != '(') continue;
        /* walk back over the identifier */
        size_t j = i;
        while (j > 0) {
            unsigned char p = (unsigned char)text[j - 1];
            if (isalnum(p) || p == '_') j--;
            else break;
        }
        size_t n = i - j;
        if (n == 0 || n >= NAMELEN) continue;
        if (!(isalpha((unsigned char)text[j]) || text[j] == '_')) continue;
        char name[NAMELEN];
        memcpy(name, text + j, n);
        name[n] = '\0';
        sym_insert(name, fidx, line);
    }
    free(text);
}

static int walk_sources(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    int n = 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[MAXPATH];
        path_join(path, sizeof path, dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) { n += walk_sources(path); continue; }
        size_t l = strlen(e->d_name);
        if (l > 2 && strcmp(e->d_name + l - 2, ".c") == 0) { index_file(path); n++; }
    }
    closedir(d);
    return n;
}

/* Count the parameters of a Python def; p points just after '(' .
 * Returns the count; variadic is set when args or kwargs are starred. */
static int py_count_params(const char *p, int *variadic) {
    int depth = 1, params = 0, any = 0, star = 0;
    for (; *p; p++) {
        char c = *p;
        if (c == '(' || c == '[' || c == '{') { depth++; continue; }
        if (c == ')' || c == ']' || c == '}') {
            depth--;
            if (depth == 0) break;
            continue;
        }
        if (c == ',' && depth == 1) {
            if (any) params++;
            any = 0;
            continue;
        }
        if (depth == 1 && !isspace((unsigned char)c)) {
            if (!any && c == '*') star = 1;
            any = 1;
        }
    }
    if (any) params++;
    if (variadic) *variadic = star;
    return params;
}

static void py_insert(const char *name, int arity) {
    if (!name[0] || strlen(name) >= NAMELEN) return;
    unsigned h = hash_str(name) & (TLOTS - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        sym_t *e = &g_py[(h + probe) & (TLOTS - 1)];
        if (!e->used) {
            snprintf(e->name, NAMELEN, "%s", name);
            e->line = arity;
            e->used = 1;
            return;
        }
        if (strcmp(e->name, name) == 0) {
            if (e->line != arity) { e->line = -2; g_multi_arity++; }
            return;
        }
    }
}

/* -3 = no such def, -2 = several defs disagree, -1 = variadic */
static int py_arity_of(const char *name) {
    if (!name[0]) return -3;
    unsigned h = hash_str(name) & (TLOTS - 1);
    for (unsigned probe = 0; probe < 64; probe++) {
        const sym_t *e = &g_py[(h + probe) & (TLOTS - 1)];
        if (!e->used) return -3;
        if (strcmp(e->name, name) == 0) return e->line;
    }
    return -3;
}

static void index_py_file(const char *path) {
    size_t len = 0;
    char *text = slurp(path, &len);
    if (!text) return;
    for (size_t i = 0; i + 4 < len; i++) {
        if (text[i] != 'd' || strncmp(text + i, "def ", 4) != 0) continue;
        size_t ls = i;
        while (ls > 0 && text[ls - 1] != '\n') ls--;
        int only_ws = 1;
        for (size_t k = ls; k < i; k++)
            if (!isspace((unsigned char)text[k])) { only_ws = 0; break; }
        if (!only_ws) continue;
        size_t j = i + 4;
        while (text[j] == ' ' || text[j] == '\t') j++;
        size_t ns = j;
        while (isalnum((unsigned char)text[j]) || text[j] == '_') j++;
        if (j == ns || text[j] != '(') continue;
        size_t nl = j - ns;
        if (nl >= NAMELEN) continue;
        char name[NAMELEN];
        memcpy(name, text + ns, nl);
        name[nl] = 0;
        int variadic = 0;
        int arity = py_count_params(text + j + 1, &variadic);
        size_t k = j + 1;
        while (k < len && isspace((unsigned char)text[k])) k++;
        int is_self = k + 5 <= len && strncmp(text + k, "self", 4) == 0 &&
                      !(isalnum((unsigned char)text[k + 4]) || text[k + 4] == '_');
        int is_cls = k + 4 <= len && strncmp(text + k, "cls", 3) == 0 &&
                     !(isalnum((unsigned char)text[k + 3]) || text[k + 3] == '_');
        if (is_self || is_cls) arity--;
        py_insert(name, variadic ? -1 : arity);
    }
    free(text);
}

static int walk_py(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    int n = 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[MAXPATH];
        path_join(path, sizeof path, dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) { n += walk_py(path); continue; }
        size_t l = strlen(e->d_name);
        if (l > 3 && strcmp(e->d_name + l - 3, ".py") == 0) { index_py_file(path); n++; }
    }
    closedir(d);
    return n;
}

/* ------------------------------------------------------------- gate bits */

/* Minimal JSON helpers: enough for gate.json, no dependency. */

static const char *find_key(const char *json, const char *key) {
    char pat[128];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return NULL;
    p += strlen(pat);
    while (*p && *p != ':') p++;
    if (*p == ':') p++;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static int json_string(const char *json, const char *key, char *out, size_t cap) {
    const char *p = find_key(json, key);
    if (!p || *p != '"') return 0;
    p++;
    size_t n = 0;
    while (*p && *p != '"' && n + 1 < cap) out[n++] = *p++;
    out[n] = '\0';
    return 1;
}

static int json_array_len(const char *json, const char *key) {
    const char *p = find_key(json, key);
    if (!p || *p != '[') return -1;
    p++;
    int depth = 0, count = 0;
    while (*p) {
        char c = *p;
        if (c == '"') {
            p++;
            while (*p && *p != '"') { if (*p == 92 && p[1]) p++; p++; }
            if (!*p) return count;           /* unterminated string: stop, do not run off */
            p++;
            if (depth == 0) count++;
            continue;
        }
        if (c == '[' || c == '{') { depth++; p++; continue; }
        if (c == ']' || c == '}') {
            if (depth == 0) return count;
            depth--; p++; continue;
        }
        if (depth == 0 && (c == '-' || isdigit((unsigned char)c))) {
            count++;
            while (*p && (isalnum((unsigned char)*p) || *p == '.' || *p == '-' ||
                          *p == '+' || *p == 'e')) p++;
            continue;
        }
        p++;
    }
    return count;
}

/* Count top-level commas inside the parameter list that starts at '(' in text+off.
 * Returns -1 when the list cannot be read. */
static int count_params(const char *text, size_t off, int *out_simple) {
    while (text[off] && text[off] != '(') off++;
    if (!text[off]) return -1;
    /* Skip a leading '(' unless this is a call-like prototype. */
    int depth = 1;
    size_t i = off + 1;
    int params = 1, nonspace = 0;
    int has_opaque = 0;
    for (; text[i]; i++) {
        char c = text[i];
        if (c == '(') depth++;
        else if (c == ')') {
            depth--;
            if (depth == 0) break;
        } else if (depth == 1 && c == ',') {
            params++;
        } else if (depth == 1 && !isspace((unsigned char)c)) {
            nonspace = 1;
        } else if (depth >= 1 && c == '*') {
            /* char **x : opaque to a text fixture */
            if (text[i + 1] == '*') has_opaque = 1;
        }
    }
    if (!nonspace) return 0;
    if (text[i] != ')') return -1;
    if (strstr(text + off, "char **") && strstr(text + off, "char **") < text + i) has_opaque = 1;
    if (out_simple) *out_simple = has_opaque ? 0 : 1;
    return params;
}

/* ------------------------------------------------------- PoP module map */

#define MODPATH 160
#define MODFILES 8

typedef struct {
    char path[MODPATH];      /* slermes_cli/backup.py */
    char files[MODFILES][MODPATH];
    int nfiles;
    int nports;
    unsigned char seen;
} mod_t;

static mod_t *g_mods;
static int g_nmods, g_mods_cap;



static int mod_cmp(const void *a, const void *b) {
    return strcmp(((const mod_t *)a)->path, ((const mod_t *)b)->path);
}

static mod_t *mod_find(const char *path) {
    if (!g_nmods) return NULL;
    mod_t key;
    memset(&key, 0, sizeof key);
    snprintf(key.path, MODPATH, "%s", path);
    return (mod_t *)bsearch(&key, g_mods, (size_t)g_nmods, sizeof(mod_t), mod_cmp);
}

static void mod_add_file(mod_t *m, const char *file) {
    for (int i = 0; i < m->nfiles; i++)
        if (strcmp(m->files[i], file) == 0) return;
    if (m->nfiles >= MODFILES) return;
    snprintf(m->files[m->nfiles], MODPATH, "%s", file);
    m->nfiles++;
}

/* Scan one .c file for `PoP: sym @ module.py:fn` and bind it to its module. */
static void pop_scan_file(const char *path) {
    size_t len = 0;
    char *text = slurp(path, &len);
    if (!text) return;
    const char *p = text;
    while ((p = strstr(p, "PoP:")) != NULL) {
        const char *at = strstr(p, " @ ");
        if (!at || at - p > 120) { p += 4; continue; }
        const char *mod = at + 3;
        const char *colon = mod;
        while (*colon && *colon != ':' && *colon != ' ' && colon - mod < MODPATH - 1) colon++;
        if (*colon != ':') { p = at; continue; }
        size_t mlen = (size_t)(colon - mod);
        char modpath[MODPATH];
        memcpy(modpath, mod, mlen);
        modpath[mlen] = 0;
        mod_t *m = mod_find(modpath);
        if (m) {
            mod_add_file(m, path);
            m->nports++;
        }
        p = colon;
    }
    free(text);
}

static int pop_walk(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    int n = 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[MAXPATH];
        path_join(path, sizeof path, dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) { n += pop_walk(path); continue; }
        size_t l = strlen(e->d_name);
        if (l > 2 && strcmp(e->d_name + l - 2, ".c") == 0) { pop_scan_file(path); n++; }
    }
    closedir(d);
    return n;
}

/* Re-run the walk, but record the module path (relative to the quarry root) so the map can
 * tell MIRRORED from HOMELESS. */
static void mod_register(const char *rel) {
    if (g_nmods == g_mods_cap) {
        g_mods_cap = g_mods_cap ? g_mods_cap * 2 : 4096;
        g_mods = (mod_t *)realloc(g_mods, sizeof(mod_t) * (size_t)g_mods_cap);
    }
    mod_t *m = &g_mods[g_nmods++];
    memset(m, 0, sizeof *m);
    snprintf(m->path, MODPATH, "%s", rel);
}

static int skip_dir(const char *n) {
    static const char *bad[] = { ".git", ".venv", "venv", "node_modules", "site-packages",
        "__pycache__", ".tox", "dist", "build", ".mypy_cache", ".pytest_cache", "tests", 0 };
    for (int i = 0; bad[i]; i++) if (strcmp(n, bad[i]) == 0) return 1;
    return 0;
}

/* A nested checkout is not part of the quarry: if the directory holds a .git entry it is a
 * repository of its own (the quarry contains a full slermes clone, which alone would add
 * 51k modules to the map). */
static int is_nested_repo(const char *dir) {
    char probe[MAXPATH];
    path_join(probe, sizeof probe, dir, ".git");
    struct stat st;
    return stat(probe, &st) == 0;
}

static int mod_walk(const char *root, const char *dir, const char *prefix) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    int n = 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[MAXPATH];
        path_join(path, sizeof path, dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0) continue;
        char rel[MODPATH];
        if (prefix[0]) snprintf(rel, sizeof rel, "%s/%s", prefix, e->d_name);
        else snprintf(rel, sizeof rel, "%s", e->d_name);
        if (S_ISDIR(st.st_mode)) { if (!skip_dir(e->d_name) && !is_nested_repo(path)) n += mod_walk(root, path, rel); continue; }
        size_t l = strlen(e->d_name);
        if (l > 3 && strcmp(e->d_name + l - 3, ".py") == 0) { mod_register(rel); n++; }
    }
    closedir(d);
    return n;
}

static int pop_report(void) {
    char src_dir[MAXPATH];
    path_join(src_dir, sizeof src_dir, g_repo, "src");
    int nc = pop_walk(src_dir);

    qsort(g_mods, (size_t)g_nmods, sizeof(mod_t), mod_cmp);

    int mirrored = 0, homeless = 0, split = 0, empty_mirror = 0, no_pop = 0;
    for (int i = 0; i < g_nmods; i++) {
        mod_t *m = &g_mods[i];
        char expected[MAXPATH];
        size_t plen = strlen(m->path);
        snprintf(expected, sizeof expected, "%s/src/%.*s.c", g_repo, (int)(plen - 3), m->path);
        struct stat st;
        int has_c = stat(expected, &st) == 0;
        if (m->nfiles == 0) {
            if (has_c) empty_mirror++;
            else no_pop++;
        } else if (m->nfiles >= 2) {
            split++;
        } else if (has_c && strcmp(m->files[0], expected) == 0) {
            mirrored++;
        } else if (has_c && strstr(m->files[0], m->path) != NULL) {
            mirrored++;          /* same mirrored name, different prefix */
        } else {
            homeless++;
        }
    }
    printf("wc_census --pop: %d .c files, %d modules\n", nc, g_nmods);
    printf("  MIRRORED      %6d\n", mirrored);
    printf("  HOMELESS      %6d\n", homeless);
    printf("  SPLIT         %6d\n", split);
    printf("  EMPTY_MIRROR  %6d\n", empty_mirror);
    printf("  NO_POP        %6d\n", no_pop);
    return 0;
}

/* ------------------------------------------------- harness arity audit */

typedef struct {
    int with_extern;
    int zero_call;
    int matches;
    int never_called;
    int no_extern;
} arity_tally_t;

static arity_tally_t g_a;

static int slice_nargs(const char *s, size_t n) {
    size_t a = 0, b = n;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    size_t len = b - a;
    if (len == 0) return 0;
    if (len == 4 && strncmp(s + a, "void", 4) == 0) return 0;
    int commas = 0;
    for (size_t i = a; i < b; i++) if (s[i] == ',') commas++;
    return commas + 1;
}

/* Reproduce the Python audit's reading exactly: first `extern` prototype, then every
 * `name(...)` call in the rest of the file, counting top-level commas up to the first ')'. */
static void audit_arity_text(const char *src, const char *gate, int limit, int *shown) {
    const char *ext = src;
    const char *lp = NULL, *rp = NULL;
    /* Find an `extern` that really is a prototype: params without ';', and a ')' followed by
     * ';' -- Python's regex requires both, and without it a stray "extern" in a comment or a
     * definition makes the whole file unreadable. */
    while ((ext = strstr(ext, "extern")) != NULL) {
        const char *l = strchr(ext, '(');
        if (!l) break;
        const char *semi = strchr(ext, ';');
        if (semi && semi < l) { ext = semi; continue; }
        int depth = 1;
        const char *r = l + 1;
        for (; *r; r++) {
            if (*r == '(') depth++;
            else if (*r == ')') { depth--; if (depth == 0) break; }
        }
        if (!*r) break;
        const char *after = r + 1;
        while (*after && isspace((unsigned char)*after)) after++;
        if (*after != ';') { ext = r; continue; }
        lp = l; rp = r;
        break;
    }
    if (!lp || !rp) { g_a.no_extern++; return; }
    const char *ids = lp;
    while (ids > ext && (isspace((unsigned char)ids[-1]))) ids--;
    const char *ide = ids;
    while (ids > ext && (isalnum((unsigned char)ids[-1]) || ids[-1] == '_')) ids--;
    if (ids == ide) { g_a.no_extern++; return; }
    char fn[128];
    size_t fl = (size_t)(ide - ids);
    if (fl >= sizeof fn) fl = sizeof fn - 1;
    memcpy(fn, ids, fl);
    fn[fl] = 0;

    int need = slice_nargs(lp + 1, (size_t)(rp - lp - 1));

    g_a.with_extern++;
    /* Python searches the file with the prototype cut out, so a call written ABOVE the
     * extern still counts. Both sides of the cut are scanned. */
    int calls = 0, all_zero = 1, ok = 0;
    const char *seg_from[2] = { src, rp + 1 };
    const char *seg_to[2] = { ext, NULL };
    for (int s = 0; s < 2; s++) {
        const char *p = seg_from[s];
        while (*p) {
            if (seg_to[s] && p >= seg_to[s]) break;
            if (strncmp(p, fn, fl) == 0 &&
                (p == src || !(isalnum((unsigned char)p[-1]) || p[-1] == '_'))) {
                const char *q = p + fl;
                while (*q == ' ' || *q == '\t') q++;
                if (*q == '(') {
                    if (seg_to[s] && q >= seg_to[s]) break;
                    const char *close = strchr(q, ')');
                    if (!close) break;
                    int got = slice_nargs(q + 1, (size_t)(close - q - 1));
                    calls++;
                    if (got != 0) all_zero = 0;
                    if (got == need) ok = 1;
                    p = close + 1;
                    continue;
                }
            }
            p++;
        }
    }
    if (calls == 0) { g_a.never_called++; return; }
    if (all_zero && need > 0) {
        g_a.zero_call++;
        if (limit < 0 || *shown < limit) {
            printf("  needs %2d args  %s  (%s)\n", need, gate, fn);
            (*shown)++;
        }
    } else if (ok) {
        g_a.matches++;
    }
}

static void audit_arity_gate(const char *gates_dir, const char *name, int limit, int *shown) {
    char dir[MAXPATH], path[MAXPATH];
    path_join(dir, sizeof dir, gates_dir, name);
    path_join(path, sizeof path, dir, "harness.c");
    char *src = slurp(path, NULL);
    if (!src) return;
    audit_arity_text(src, name, limit, shown);
    free(src);
}

/* ------------------------------------------------------------- reporting */

typedef struct {
    int sentinel;
    int wired;
    int no_harness;
    int arity_mismatch;
    int arity_ok;
    int py_unknown;
    int opaque;
    int stub;
    int unknown_sym;
} tally_t;

static tally_t g_t;

/* A stub is a body whose every statement is either `(void)param;` or a return of a
 * literal (`return "x";`, `return strdup("x");`, `return NULL;`). Anything else -- a call,
 * an assignment, an if -- means the body does something. */
static int stmt_is_void(const char *s, size_t n) {
    size_t i = 0;
    while (i < n && isspace((unsigned char)s[i])) i++;
    if (n - i < 6 || strncmp(s + i, "(void)", 6) != 0) return 0;
    i += 6;
    while (i < n && isspace((unsigned char)s[i])) i++;
    if (i >= n) return 0;
    for (; i < n; i++)
        if (!(isalnum((unsigned char)s[i]) || s[i] == '_' || s[i] == '[' || s[i] == ']' ||
              s[i] == '.' || s[i] == '-' || s[i] == '>'))
            return 0;
    return 1;
}

static int stmt_is_literal_return(const char *s, size_t n) {
    size_t i = 0;
    while (i < n && isspace((unsigned char)s[i])) i++;
    if (n - i < 7 || strncmp(s + i, "return", 6) != 0) return 0;
    i += 6;
    while (i < n && isspace((unsigned char)s[i])) i++;
    if (i + 4 <= n && strncmp(s + i, "NULL", 4) == 0) return 1;
    if (i + 6 <= n && strncmp(s + i, "strdup", 6) == 0) {
        i += 6;
        while (i < n && isspace((unsigned char)s[i])) i++;
    }
    return i < n && s[i] == '"';
}

static int is_stub_body(const char *text, size_t off) {
    size_t i = off;
    while (text[i] && text[i] != ')') i++;
    if (!text[i]) return 0;
    i++;
    while (text[i] && text[i] != '{') {
        if (text[i] == ';') return 0;      /* a prototype, not a definition */
        i++;
    }
    if (!text[i]) return 0;
    i++;                                    /* first char of the body */
    size_t end = i;
    int depth = 1, pdepth = 0;
    for (; text[end]; end++) {
        if (text[end] == '{') depth++;
        else if (text[end] == '}') { depth--; if (depth == 0) break; }
    }
    if (!text[end] || end - i > 800) return 0;

    int voids = 0, rets = 0, bad = 0;
    size_t seg = i;
    for (size_t k = i; k <= end; k++) {
        char c = text[k];
        if (c == '(' || c == '[') pdepth++;
        else if (c == ')' || c == ']') { if (pdepth > 0) pdepth--; }
        if (pdepth > 0) continue;
        if (c != ';' && c != '}') continue;
        size_t a = seg, b = k;
        while (a < b && isspace((unsigned char)text[a])) a++;
        /* strip leading/trailing braces and whitespace */
        while (a < b && (text[a] == '{' || text[a] == '}')) a++;
        while (b > a && isspace((unsigned char)text[b - 1])) b--;
        if (a == b) { seg = k + 1; continue; }
        if (stmt_is_void(text + a, b - a)) voids++;
        else if (stmt_is_literal_return(text + a, b - a)) rets++;
        else bad++;
        seg = k + 1;
    }
    return voids > 0 && rets > 0 && bad == 0;
}

static void census_gate(const char *gates_dir, const char *name, FILE *tsv) {
    char dir[MAXPATH], path[MAXPATH];
    path_join(dir, sizeof dir, gates_dir, name);
    path_join(path, sizeof path, dir, "gate.json");
    size_t jlen = 0;
    char *json = slurp(path, &jlen);
    if (!json) return;

    char c_fn[NAMELEN] = "", py_fn[NAMELEN] = "", py_mod[NAMELEN] = "";
    json_string(json, "c_fn", c_fn, sizeof c_fn);
    json_string(json, "py_fn", py_fn, sizeof py_fn);
    json_string(json, "py_module", py_mod, sizeof py_mod);
    /* py_fn may be absent; the gate name carries it after the last "__". */
    if (!py_fn[0]) {
        const char *us = strstr(name, "__");
        if (us) {
            const char *last = us;
            const char *q = us;
            while ((q = strstr(q + 2, "__")) != NULL) last = q;
            snprintf(py_fn, sizeof py_fn, "%s", last + 2);
        }
    }
    int inputs = json_array_len(json, "inputs");

    path_join(path, sizeof path, dir, "harness.c");
    size_t hlen = 0;
    char *harness = slurp(path, &hlen);

    int sentinel = harness && strstr(harness, "gap_sentinel");
    int body_is_stub = 0;
    int verdict_params = -1, opaque = 0;
    const char *where = "";
    if (!sentinel && c_fn[0]) {
        const sym_t *s = sym_find(c_fn);
        if (s) {
            char *src = slurp(g_files[s->file], NULL);
            if (src) {
                /* find the definition line */
                size_t off = 0;
                int line = 1;
                while (src[off] && line < s->line) { if (src[off] == '\n') line++; off++; }
                const char *def = strstr(src + off, c_fn);
                if (def) {
                    int simple = 0;
                    verdict_params = count_params(src, (size_t)(def - src) + strlen(c_fn), &simple);
                    opaque = !simple;
                    if (verdict_params > 0) {
                        body_is_stub = is_stub_body(src, (size_t)(def - src));
                        g_t.stub += body_is_stub;
                    }
                }
                free(src);
            }
            where = s ? g_files[s->file] : "";
        } else {
            g_t.unknown_sym++;
        }
    }

    if (!harness) g_t.no_harness++;
    else if (sentinel) g_t.sentinel++;
    else {
        g_t.wired++;
        int py_p = py_arity_of(py_fn);
        if (py_p < 0) g_t.py_unknown++;
        else if (verdict_params >= 0) {
            if (py_p == verdict_params) g_t.arity_ok++;
            else g_t.arity_mismatch++;
        }
        if (opaque) g_t.opaque++;
    }

    if (tsv)
        fprintf(tsv, "%s\t%s\t%s\t%d\t%d\t%d\t%s\t%d\t%d\n", name,
                !harness ? "NO_HARNESS" : sentinel ? "SENTINEL" : "WIRED",
                c_fn, verdict_params, inputs, opaque, where, py_arity_of(py_fn),
                body_is_stub);

    free(json);
    free(harness);
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

int main(int argc, char **argv) {
    const char *gates = "tests/watercup/gates";
    const char *tsv_path = NULL, *only = NULL;
    const char *quarry = NULL;
    int pop_mode = 0;
    int arity_mode = 0;
    int arity_limit = -1;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--gates") && i + 1 < argc) gates = argv[++i];
        else if (!strcmp(argv[i], "--tsv") && i + 1 < argc) tsv_path = argv[++i];
        else if (!strcmp(argv[i], "--gate") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "--quarry") && i + 1 < argc) quarry = argv[++i];
        else if (!strcmp(argv[i], "--pop")) pop_mode = 1;
        else if (!strcmp(argv[i], "--arity")) arity_mode = 1;
        else if (!strcmp(argv[i], "--prefix") && i + 1 < argc) g_prefix = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) arity_limit = atoi(argv[++i]);
        else {
            fprintf(stderr,
                "usage: %s [--repo DIR] [--gates DIR] [--tsv FILE] [--gate NAME]\n", argv[0]);
            return 2;
        }
    }

    g_sym = (sym_t *)calloc(TLOTS, sizeof(sym_t));
    g_py = (sym_t *)calloc(TLOTS, sizeof(sym_t));
    if (!g_sym || !g_py) { fprintf(stderr, "out of memory\n"); return 1; }

    if (pop_mode) {
        if (!quarry) { fprintf(stderr, "--pop needs --quarry DIR\n"); return 2; }
        mod_walk(quarry, quarry, "");
        return pop_report();
    }

    char src_dir[MAXPATH];
    path_join(src_dir, sizeof src_dir, g_repo, "src");
    int nsrc = walk_sources(src_dir);

    /* The Python arity is the reference: a port with a different parameter count cannot be
     * compared input-for-input, whatever the fixture looks like. The quarry is the only
     * place the .py sources live (the repo keeps its twins, not the originals). */
    int npy = 0;
    if (quarry) npy = walk_py(quarry);

    char gates_dir[MAXPATH];
    path_join(gates_dir, sizeof gates_dir, g_repo, gates);

    FILE *tsv = tsv_path ? fopen(tsv_path, "wb") : NULL;
    if (tsv) fputs("gate\tstate\tc_fn\tparams\tinputs\topaque\tfile\tpy_arity\tstub\n", tsv);

    DIR *d = opendir(gates_dir);
    if (!d) { fprintf(stderr, "cannot open %s\n", gates_dir); return 1; }

    char **names = (char **)calloc(MAXGATES, sizeof(char *));
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && n < MAXGATES) {
        if (e->d_name[0] == '.') continue;
        if (only && strcmp(only, e->d_name) != 0) continue;
        names[n++] = strdup(e->d_name);
    }
    closedir(d);
    qsort(names, (size_t)n, sizeof(char *), cmp_str);

    if (arity_mode) {
        int shown = 0;
        size_t plen = g_prefix ? strlen(g_prefix) : 0;
        for (int i = 0; i < n; i++) {
            if (plen && strncmp(names[i], g_prefix, plen) != 0) continue;
            audit_arity_gate(gates_dir, names[i], arity_limit, &shown);
        }
        printf("harness arity: %d with extern | %d zero-arg calls | %d match | "
               "%d never called | %d no extern\n",
               g_a.with_extern, g_a.zero_call, g_a.matches, g_a.never_called, g_a.no_extern);
        return 0;
    }

    for (int i = 0; i < n; i++) census_gate(gates_dir, names[i], tsv);
    if (tsv) fclose(tsv);

    printf("wc_census: %d .c files, %d .py defs, %d gates\n", nsrc, npy, n);
    printf("  sentinel        %6d\n", g_t.sentinel);
    printf("  wired           %6d\n", g_t.wired);
    printf("  no harness      %6d\n", g_t.no_harness);
    printf("    arity ok      %6d\n", g_t.arity_ok);
    printf("    arity drift   %6d\n", g_t.arity_mismatch);
    printf("    opaque params %6d\n", g_t.opaque);
    printf("    stub body     %6d\n", g_t.stub);
    printf("  unknown symbol  %6d\n", g_t.unknown_sym);
    return 0;
}
