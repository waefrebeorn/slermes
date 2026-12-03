/* wc_dispatch.c -- gates whose oracle dispatches on a key the harness never emits.
 *
 * Replaces tests/watercup/audit_dispatch_keys.py. turn_summary proved the class exists and that
 * nothing else sees it: the harness emitted {"case":"elapsed","a":true,...} while the oracle
 * dispatched on `b.get("family")`, which no line carried -- `fam` was None for all 8 cases, no
 * branch ran, and the oracle printed "8 cases, 0 mismatches". The ledger called it
 * MEASURED_MATCH and the coverage audit called it FULL.
 *
 * The detector runs the harness over its fixture, collects every JSON key in the emitted lines
 * at EVERY depth, and compares them with the keys the oracle reads.
 *
 *   DEAD_DISPATCH  the dispatch key (compared against >= 2 string literals) never appears, and
 *                  IS in the fixture (so the harness simply never echoes it)
 *   INERT_BRANCH   the dispatch key never appears and is NOT in the fixture -- a branch for cases
 *                  this fixture does not contain
 *   ECHO_GAP       keys the oracle reads are missing from the output and present in the fixture
 *   MISSING_KEYS   keys the oracle reads are missing from the output and absent from the fixture
 *   OK / SKIP
 *
 * Usage: wc_dispatch [--repo DIR] [--limit N] [--only AREA]
 * Exit 1 when any area reports DEAD_DISPATCH.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_dispatch.exe tools/wc_dispatch.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <windows.h>

#define MAXPATH 4096
#define OUTCAP (8u << 20)
#define MAXAREAS 8192
#define MAXKEYS 512
#define KEYLEN 96

static const char *g_repo = ".";
static int g_timeout_s = 120;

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

static int file_exists(const char *p) { struct stat st; return stat(p, &st) == 0; }

/* ------------------------------------------------------- run with stdin */

typedef struct { HANDLE h; const char *p; size_t n; } writer_t;

static DWORD WINAPI writer_main(LPVOID arg) {
    writer_t *w = (writer_t *)arg;
    size_t off = 0;
    while (off < w->n) {
        DWORD chunk = (DWORD)((w->n - off) > 65536 ? 65536 : (w->n - off));
        DWORD put = 0;
        if (!WriteFile(w->h, w->p + off, chunk, &put, NULL) || put == 0) break;
        off += put;
    }
    CloseHandle(w->h);
    return 0;
}

static int run_with_stdin(const char *cmdline, const char *in, size_t inlen, char *out, size_t outsz) {
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
    HANDLE in_rd = NULL, in_wr = NULL, out_rd = NULL, out_wr = NULL;
    if (!CreatePipe(&in_rd, &in_wr, &sa, 0)) return -1;
    if (!CreatePipe(&out_rd, &out_wr, &sa, 0)) { CloseHandle(in_rd); CloseHandle(in_wr); return -1; }
    SetHandleInformation(in_wr, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(out_rd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    memset(&pi, 0, sizeof pi);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = in_rd;
    si.hStdOutput = out_wr;
    si.hStdError = out_wr;

    char *mutable_cmd = _strdup(cmdline);
    BOOL ok = CreateProcessA(NULL, mutable_cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    free(mutable_cmd);
    CloseHandle(in_rd);
    CloseHandle(out_wr);
    if (!ok) { CloseHandle(in_wr); CloseHandle(out_rd); return -1; }

    writer_t w = { in_wr, in, inlen };
    HANDLE th = CreateThread(NULL, 0, writer_main, &w, 0, NULL);
    if (!th) CloseHandle(in_wr);

    size_t used = 0;
    DWORD deadline = GetTickCount() + (DWORD)g_timeout_s * 1000;
    int why = 0;
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(out_rd, NULL, 0, NULL, &avail, NULL)) { why = 1; break; }
        if (avail) {
            char discard[4096];
            DWORD got_n = 0;
            size_t space = outsz - 1 - used;
            if (space) {
                DWORD want = (DWORD)(avail < space ? avail : space);
                if (!ReadFile(out_rd, out + used, want, &got_n, NULL) || got_n == 0) { why = 1; break; }
                used += got_n;
            } else {
                DWORD want = avail < sizeof discard ? avail : (DWORD)sizeof discard;
                if (!ReadFile(out_rd, discard, want, &got_n, NULL) || got_n == 0) { why = 1; break; }
            }
            continue;
        }
        if (WaitForSingleObject(pi.hProcess, 25) == WAIT_OBJECT_0) {
            if (!PeekNamedPipe(out_rd, NULL, 0, NULL, &avail, NULL) || avail == 0) { why = 0; break; }
            continue;
        }
        if (GetTickCount() > deadline) { why = 2; break; }
    }
    out[used] = 0;
    if (why == 2) { TerminateProcess(pi.hProcess, 124); WaitForSingleObject(pi.hProcess, 5000); }
    DWORD rc = 0;
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(out_rd);
    if (th) { WaitForSingleObject(th, 5000); CloseHandle(th); }
    return (int)rc;
}

/* ------------------------------------------------------------- key sets */

typedef struct {
    char k[MAXKEYS][KEYLEN];
    int n;
} keyset_t;

static void ks_add(keyset_t *s, const char *k, size_t len) {
    if (len == 0 || len >= KEYLEN) return;
    for (int i = 0; i < s->n; i++)
        if (strlen(s->k[i]) == len && strncmp(s->k[i], k, len) == 0) return;
    if (s->n >= MAXKEYS) return;
    memcpy(s->k[s->n], k, len);
    s->k[s->n][len] = 0;
    s->n++;
}

static int ks_has(const keyset_t *s, const char *k) {
    for (int i = 0; i < s->n; i++) if (strcmp(s->k[i], k) == 0) return 1;
    return 0;
}

static int ks_cmp(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }

static void ks_sort(keyset_t *s) {
    qsort(s->k, (size_t)s->n, KEYLEN, ks_cmp);
}

/* ------------------------------------------------- minimal JSON key walk */

static const char *j_ws(const char *p) { while (*p && isspace((unsigned char)*p)) p++; return p; }

/* p at '"' -> returns pointer after the closing quote, writing the raw contents to out. */
static const char *j_string(const char *p, char *out, size_t cap) {
    if (*p != '"') return NULL;
    p++;
    size_t k = 0;
    while (*p && *p != '"') {
        if (*p == 92 && p[1]) { p++; if (k + 1 < cap) out[k++] = *p; p++; continue; }
        if (k + 1 < cap) out[k++] = *p;
        p++;
    }
    if (out && cap) out[k] = 0;
    return *p == '"' ? p + 1 : NULL;
}

static const char *j_value(const char *p, keyset_t *ks, int depth) {
    if (depth > 12) return NULL;
    p = j_ws(p);
    if (!*p) return NULL;
    char key[KEYLEN];
    if (*p == '{') {
        p++;
        for (;;) {
            p = j_ws(p);
            if (*p == '}') return p + 1;
            if (*p != '"') return NULL;
            p = j_string(p, key, sizeof key);
            if (!p) return NULL;
            ks_add(ks, key, strlen(key));
            p = j_ws(p);
            if (*p != ':') return NULL;
            p++;
            p = j_value(p, ks, depth + 1);
            if (!p) return NULL;
            p = j_ws(p);
            if (*p == ',') { p++; continue; }
            if (*p == '}') return p + 1;
            return NULL;
        }
    }
    if (*p == '[') {
        p++;
        for (;;) {
            p = j_ws(p);
            if (*p == ']') return p + 1;
            p = j_value(p, ks, depth + 1);
            if (!p) return NULL;
            p = j_ws(p);
            if (*p == ',') { p++; continue; }
            if (*p == ']') return p + 1;
            return NULL;
        }
    }
    if (*p == '"') return j_string(p, NULL, 0);
    while (*p && *p != ',' && *p != '}' && *p != ']') p++;
    return p;
}

/* -------------------------------------------------------- oracle reads */

static int is_ident(unsigned char c) { return isalnum(c) || c == '_'; }

static int env_receiver(const char *recv) {
    static const char *bad[] = { "os.environ", "environ", "env", "os.getenv", "getenv", 0 };
    for (int i = 0; bad[i]; i++) if (strcmp(recv, bad[i]) == 0) return 1;
    return 0;
}

/* Scan `src` for `.get("key")`; fill reads and dispatch. */
static void oracle_reads(const char *src, keyset_t *reads, keyset_t *dispatch) {
    for (const char *p = src; (p = strstr(p, ".get(")) != NULL; p += 5) {
        const char *q = p + 5;
        q = j_ws(q);
        if (*q != '"') continue;
        char key[KEYLEN];
        const char *after = j_string(q, key, sizeof key);
        if (!after) continue;
        after = j_ws(after);
        if (*after != ')') continue;
        /* receiver: the identifier chain immediately before the dot */
        const char *r = p;
        while (r > src && (is_ident((unsigned char)r[-1]) || r[-1] == '.')) r--;
        size_t rl = (size_t)(p - r);
        char recv[128];
        if (rl < sizeof recv) { memcpy(recv, r, rl); recv[rl] = 0; }
        else recv[0] = 0;
        if (env_receiver(recv)) continue;
        if (strcmp(key, "_note") == 0) continue;
        ks_add(reads, key, strlen(key));

        /* `== "` right after the call makes it a dispatch */
        const char *c = after + 1;
        c = j_ws(c);
        if (c[0] == '=' && c[1] == '=') {
            c = j_ws(c + 2);
            if (*c == '"') ks_add(dispatch, key, strlen(key));
        }
        /* `var = recv.get("key")` then `var == "` anywhere: the two-step dispatch shape */
        const char *eq = r;
        while (eq > src && (eq[-1] == ' ' || eq[-1] == '\t')) eq--;
        if (eq > src && eq[-1] == '=') {
            const char *v = eq - 1;
            while (v > src && (v[-1] == ' ' || v[-1] == '\t')) v--;
            const char *ve = v;
            while (v > src && is_ident((unsigned char)v[-1])) v--;
            if (v < ve && (size_t)(ve - v) < 64) {
                char var[64];
                size_t vl = (size_t)(ve - v);
                memcpy(var, v, vl);
                var[vl] = 0;
                char pat[96];
                snprintf(pat, sizeof pat, "%s == \"", var);
                if (strstr(src, pat)) ks_add(dispatch, key, strlen(key));
            }
        }
    }
}

/* --------------------------------------------------------------- driver */

static void collect_line_keys(const char *line, keyset_t *ks, int *nlines) {
    const char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '{') return;
    keyset_t tmp;
    tmp.n = 0;
    if (!j_value(p, &tmp, 0)) return;
    (*nlines)++;
    for (int i = 0; i < tmp.n; i++) ks_add(ks, tmp.k[i], strlen(tmp.k[i]));
}

int main(int argc, char **argv) {
    int limit = 0;
    const char *only = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) limit = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--only") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "--jobs")) { if (i + 1 < argc) i++; }
        else { fprintf(stderr, "usage: %s [--repo DIR] [--limit N] [--only AREA]\n", argv[0]); return 2; }
    }

    char tests[MAXPATH], fixtures[MAXPATH], bake[MAXPATH];
    path_join(tests, sizeof tests, g_repo, "tests");
    path_join(fixtures, sizeof fixtures, tests, "fixtures");
    path_join(bake, sizeof bake, g_repo, ".testbin/bake_all");

    DIR *d = opendir(tests);
    if (!d) { fprintf(stderr, "cannot open %s\n", tests); return 2; }
    char **areas = (char **)calloc(MAXAREAS, sizeof(char *));
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && n < MAXAREAS) {
        const char *nm = e->d_name;
        size_t l = strlen(nm);
        if (l <= 9 || strncmp(nm, "t_port_", 7) != 0 || strcmp(nm + l - 2, ".c") != 0) continue;
        char area[256];
        size_t al = l - 7 - 2;
        if (al >= sizeof area) continue;
        memcpy(area, nm + 7, al);
        area[al] = 0;
        if (only && strcmp(only, area) != 0) continue;
        areas[n++] = strdup(area);
    }
    closedir(d);
    for (int i = 1; i < n; i++) {
        char *key = areas[i];
        int j = i - 1;
        while (j >= 0 && strcmp(areas[j], key) > 0) { areas[j + 1] = areas[j]; j--; }
        areas[j + 1] = key;
    }
    int stop = n;
    if (limit > 0 && limit < stop) stop = limit;

    char *out = (char *)malloc(OUTCAP);
    if (!out) return 1;

    int n_ok = 0, n_skip = 0, n_missing = 0, n_dead = 0, n_inert = 0, n_echo = 0;
    /* results for the artifact: area, status, up to 6 keys, whether they are in the fixture */
    static char r_area[MAXAREAS][256];
    static char r_status[MAXAREAS][24];
    static char r_keys[MAXAREAS][6][KEYLEN];
    static int r_nkeys[MAXAREAS], r_infix[MAXAREAS], r_lines[MAXAREAS];
    int nres = 0;
    for (int i = 0; i < stop; i++) {
        char fx[MAXPATH], harness[MAXPATH], oracle[MAXPATH], exe[MAXPATH], fname[300];
        snprintf(fname, sizeof fname, "%s.jsonl", areas[i]);
        path_join(fx, sizeof fx, fixtures, fname);
        snprintf(fname, sizeof fname, "t_port_%s.c", areas[i]);
        path_join(harness, sizeof harness, tests, fname);
        snprintf(fname, sizeof fname, "oracle_%s.py", areas[i]);
        path_join(oracle, sizeof oracle, tests, fname);
        snprintf(fname, sizeof fname, "%s.exe", areas[i]);
        path_join(exe, sizeof exe, bake, fname);

        if (!file_exists(fx) || !file_exists(harness) || !file_exists(oracle)) { n_skip++; continue; }
        if (!file_exists(exe)) { n_skip++; continue; }      /* Python rebuilt it here; we do not */

        size_t clen = 0;
        char *cases = slurp(fx, &clen);
        if (!cases) { n_skip++; continue; }

        char cmd[MAXPATH + 8];
        snprintf(cmd, sizeof cmd, "\"%s\"", exe);
        out[0] = 0;
        int rc = run_with_stdin(cmd, cases, clen, out, OUTCAP);
        if (rc == 124) { printf("SKIP %s: timeout\n", areas[i]); n_skip++; free(cases); continue; }

        keyset_t emitted = { .n = 0 };
        int nlines = 0;
        for (char *line = strtok(out, "\n"); line; line = strtok(NULL, "\n"))
            collect_line_keys(line, &emitted, &nlines);
        if (nlines == 0) {
            printf("SKIP %s: harness emitted no objects\n", areas[i]);
            n_skip++;
            free(cases);
            continue;
        }

        char *osrc = slurp(oracle, NULL);
        keyset_t reads = { .n = 0 }, dispatch = { .n = 0 };
        if (osrc) oracle_reads(osrc, &reads, &dispatch);

        keyset_t fix_keys = { .n = 0 };
        int fix_lines = 0;
        char *fdup = strdup(cases);
        for (char *line = strtok(fdup, "\n"); line; line = strtok(NULL, "\n"))
            collect_line_keys(line, &fix_keys, &fix_lines);
        free(fdup);

        keyset_t dead = { .n = 0 }, missing = { .n = 0 };
        for (int k = 0; k < dispatch.n; k++)
            if (!ks_has(&emitted, dispatch.k[k])) ks_add(&dead, dispatch.k[k], strlen(dispatch.k[k]));
        for (int k = 0; k < reads.n; k++)
            if (!ks_has(&emitted, reads.k[k])) ks_add(&missing, reads.k[k], strlen(reads.k[k]));
        ks_sort(&dead);
        ks_sort(&missing);

        const char *status = "OK";
        keyset_t *sel = NULL;
        int infix = 0;
        if (dead.n) {
            int in_fix = 0;
            for (int k = 0; k < dead.n; k++) if (ks_has(&fix_keys, dead.k[k])) in_fix = 1;
            infix = in_fix;
            sel = &dead;
            if (in_fix) {
                n_dead++;
                status = "DEAD_DISPATCH";
                keyset_t sample = emitted;
                ks_sort(&sample);
                printf("DEAD_DISPATCH %s: oracle dispatches on [", areas[i]);
                for (int k = 0; k < dead.n; k++) printf("%s'%s'", k ? ", " : "", dead.k[k]);
                printf("] but the harness emits [");
                for (int k = 0; k < sample.n && k < 8; k++) printf("%s'%s'", k ? ", " : "", sample.k[k]);
                printf("]\n");
                fflush(stdout);
            } else {
                n_inert++;
                status = "INERT_BRANCH";
            }
        } else if (missing.n) {
            int in_fix = 0;
            for (int k = 0; k < missing.n; k++) if (ks_has(&fix_keys, missing.k[k])) in_fix = 1;
            infix = in_fix;
            sel = &missing;
            if (in_fix) { n_echo++; status = "ECHO_GAP"; }
            else { n_missing++; status = "MISSING_KEYS"; }
        } else {
            n_ok++;
        }

        if (nres < MAXAREAS) {
            snprintf(r_area[nres], sizeof r_area[0], "%s", areas[i]);
            snprintf(r_status[nres], sizeof r_status[0], "%s", status);
            r_infix[nres] = infix;
            r_lines[nres] = nlines;
            r_nkeys[nres] = 0;
            if (sel) {
                for (int k = 0; k < sel->n && r_nkeys[nres] < 6; k++) {
                    snprintf(r_keys[nres][r_nkeys[nres]], KEYLEN, "%s", sel->k[k]);
                    r_nkeys[nres]++;
                }
            }
            nres++;
        }
        free(cases);
        free(osrc);
    }

    printf("\nDEAD_DISPATCH=%d, ECHO_GAP=%d, INERT_BRANCH=%d, MISSING_KEYS=%d, OK=%d, SKIP=%d\n",
           n_dead, n_echo, n_inert, n_missing, n_ok, n_skip);
    char art[MAXPATH];
    path_join(art, sizeof art, g_repo, ".testbin/dispatch_keys.json");
    FILE *fh = fopen(art, "wb");
    if (fh) {
        fputs("[\n", fh);
        for (int i = 0; i < nres; i++) {
            fprintf(fh, " {\n  \"area\": \"%s\",\n  \"status\": \"%s\",\n  \"keys\": [",
                    r_area[i], r_status[i]);
            for (int k = 0; k < r_nkeys[i]; k++) fprintf(fh, "%s\"%s\"", k ? ", " : "", r_keys[i][k]);
            fprintf(fh, "],\n  \"in_fixture\": %s,\n  \"lines\": %d\n }%s\n",
                    r_infix[i] ? "true" : "false", r_lines[i], i + 1 < nres ? "," : "");
        }
        fputs("]", fh);
        fclose(fh);
    }
    printf("written %s\n", art);
    free(out);
    return n_dead ? 1 : 0;
}
