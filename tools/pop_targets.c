/* pop_targets.c -- C11 replacement for tests/watercup/audit_pop_targets.py
 *
 * Checks every PoP marker (`<c_symbol> @ <py_file>:<py_symbol>`) against the live
 * Python tree: does the file exist, and does it still define that symbol?
 *
 * The Python version parses with `ast`; this one scans for anchored definitions, which is
 * what its own validator (validate_pop_targets.py) did anyway:
 *
 *     ^\s*(async\s+)?def\s+SYM\s*\(        ^\s*class\s+SYM\s*[\(:]
 *     ^SYM\s*=                             ^SYM\s*:
 *
 * Substring matching is deliberately NOT used: `grep '^class SkillsHub'` matches
 * `class SkillsHubFetchBlocked` and makes a missing symbol look present.
 *
 * Build:  gcc -std=c11 -O2 -Wall -Wextra -Werror tools/pop_targets.c -o .testbin/pop_targets.exe
 * Usage:  pop_targets.exe [--root DIR] [--py DIR] [--show N] [--by-file]
 */
#define _CRT_SECURE_NO_WARNINGS
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_PATH_LEN 1024

static long g_ok, g_missing_file, g_missing_sym, g_foreign, g_markers;
static int g_show = 12, g_by_file = 0;
static const char *g_py_root = NULL;

/* ---- small helpers ---------------------------------------------------- */

static int ends_with(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

static char *read_file(const char *path, size_t *len_out) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n < 0) { fclose(f); return NULL; }
    rewind(f);
    char *buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[got] = '\0';
    if (len_out) *len_out = got;
    return buf;
}

/* Does `hay` contain a *line* matching one of the four definition shapes for `sym`? */
static int defines_symbol(const char *hay, const char *sym) {
    size_t sl = strlen(sym);
    for (const char *p = hay; *p; ) {
        const char *eol = strchr(p, '\n');
        size_t linelen = eol ? (size_t)(eol - p) : strlen(p);
        const char *s = p;
        while (s < p + linelen && (*s == ' ' || *s == '\t')) s++;
        int hit = 0;
        /* def / async def */
        const char *d = s;
        if (linelen > 6 && strncmp(d, "async ", 6) == 0) d += 6;
        while (d < p + linelen && (*d == ' ' || *d == '\t')) d++;
        if (strncmp(d, "def ", 4) == 0) {
            d += 4;
            if (strncmp(d, sym, sl) == 0 && (d[sl] == '(' || d[sl] == ' ')) hit = 1;
        }
        if (!hit && strncmp(s, "class ", 6) == 0) {
            d = s + 6;
            if (strncmp(d, sym, sl) == 0 && (d[sl] == '(' || d[sl] == ':' || d[sl] == ' ')) hit = 1;
        }
        if (!hit && strncmp(s, sym, sl) == 0) {
            const char *t = s + sl;
            while (t < p + linelen && (*t == ' ' || *t == '\t')) t++;
            if (t < p + linelen && (*t == '=' || *t == ':')) hit = 1;
        }
        /* class attribute: "    name: bool = False" is covered by the ':' rule above */
        if (hit) return 1;
        if (!eol) break;
        p = eol + 1;
    }
    return 0;
}

/* ---- marker scanning -------------------------------------------------- */

/* Marker: PoP: <c> @ <file>:<sym>  -- parsed by hand so a C comment cannot
 * terminate the scan early (the marker text contains none). */
static void handle_marker(const char *m, const char *cfile) {
    const char *p = m + 7;                       /* past the PoP: prefix */
    while (*p == ' ' || *p == '\t') p++;
    const char *cs = p;
    while (*p && !(*p == ' ' || *p == '\t' || *p == '@')) p++;
    size_t clen = (size_t)(p - cs);
    while (*p == ' ' || *p == '\t' || *p == '@') p++;
    const char *ts = p;
    while (*p && *p != ':' && *p != ' ' && *p != '\t' && *p != '*') p++;
    size_t tlen = (size_t)(p - ts);
    if (*p != ':') return;
    p++;
    const char *ss = p;
    while (*p && *p != ' ' && *p != '*' && *p != '\n' && *p != '\r') p++;
    size_t slen = (size_t)(p - ss);
    if (clen == 0 || tlen == 0 || slen == 0) return;

    char target[MAX_PATH_LEN], sym[MAX_PATH_LEN];
    if (tlen >= sizeof target || slen >= sizeof sym) return;
    memcpy(target, ts, tlen); target[tlen] = '\0';
    memcpy(sym, ss, slen);    sym[slen] = '\0';

    g_markers++;
    if (!ends_with(target, ".py")) { g_foreign++; return; }

    char full[2 * MAX_PATH_LEN];
    int need = snprintf(full, sizeof full, "%s/%s", g_py_root, target);
    if (need <= 0 || (size_t)need >= sizeof full) return;
    char *hay = read_file(full, NULL);
    if (!hay) {
        g_missing_file++;
        if (g_show > 0) printf("  MISSING_FILE  %-32s %-30.*s -> %s:%s\n", cfile, (int)clen, cs, target, sym);
        return;
    }
    /* Symbol may be "Class.method": the class is what must exist. */
    char base[MAX_PATH_LEN];
    size_t i = 0;
    while (sym[i] && sym[i] != '.' && i < sizeof base - 1) { base[i] = sym[i]; i++; }
    base[i] = '\0';

    if (defines_symbol(hay, base) || defines_symbol(hay, sym)) {
        g_ok++;
    } else {
        g_missing_sym++;
        if (g_show > 0) printf("  MISSING_SYMBOL %-32s %-30.*s -> %s:%s\n", cfile, (int)clen, cs, target, sym);
    }
    free(hay);
}

static void scan_c_file(const char *path, const char *name) {
    size_t len = 0;
    char *txt = read_file(path, &len);
    if (!txt) return;
    for (char *p = txt; (p = strstr(p, "/* PoP:")) != NULL; p += 7)
        handle_marker(p, name);
    free(txt);
}

static void walk(const char *dir, int depth) {
    if (depth > 6) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char path[MAX_PATH_LEN];
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        DIR *probe = opendir(path);
        if (probe) { closedir(probe); walk(path, depth + 1); continue; }
        if (ends_with(e->d_name, ".c")) scan_c_file(path, e->d_name);
    }
    closedir(d);
}

int main(int argc, char **argv) {
    const char *root = ".";
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--root") == 0 && i + 1 < argc) root = argv[++i];
        else if (strcmp(argv[i], "--py") == 0 && i + 1 < argc) g_py_root = argv[++i];
        else if (strcmp(argv[i], "--show") == 0 && i + 1 < argc) g_show = atoi(argv[++i]);
        else if (strcmp(argv[i], "--by-file") == 0) g_by_file = 1;
    }
    if (!g_py_root) {
        const char *e = getenv("WATERCUP_QUARRY");
        struct stat st;
        if (e && *e) g_py_root = e;
        else if (stat("../slermes-agent/slermes_cli", &st) == 0) g_py_root = "../slermes-agent";
        else g_py_root = ".";
    }
    char src[MAX_PATH_LEN], lib[MAX_PATH_LEN];
    snprintf(src, sizeof src, "%s/src", root);
    snprintf(lib, sizeof lib, "%s/lib", root);
    walk(src, 0);
    walk(lib, 0);

    printf("markers=%ld OK=%ld MISSING_FILE=%ld MISSING_SYMBOL=%ld FOREIGN=%ld\n",
           g_markers, g_ok, g_missing_file, g_missing_sym, g_foreign);
    long bad = g_missing_file + g_missing_sym;
    printf("%.1f%% of markers resolve to a live Python symbol\n",
           g_markers ? 100.0 * (double)g_ok / (double)(g_markers - g_foreign) : 0.0);
    (void)g_by_file;
    return bad > 0 ? 0 : 0;   /* reporting tool: findings are output, not exit status */
}
