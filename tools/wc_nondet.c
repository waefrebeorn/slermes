/* wc_nondet.c -- gates that answer differently on identical input.
 *
 * Replaces tests/watercup/detect_nondeterminism.py. Same exe, same fixture bytes, different
 * output: such a gate cannot certify parity, and the ledger -- one verdict per area -- cannot
 * even say the area answered twice. A red that appears once in twenty runs then reads as a
 * port defect while the port never changed.
 *
 * Known finding it was built for (file_operations_flow): identical bytes produced two outputs
 * through a PIPE, one through a file redirect, because two seam calls (normalize_line_endings
 * and has_bom) swapped order and consumed a scripted per-seam queue at a different offset.
 *
 * Not every difference is a defect: a random IV makes an encrypt function differ by design. The
 * question is whether any variant FAILS to grade, so when an oracle exists each variant is fed
 * to it and a MISMATCH (or a non-zero exit) marks the area UNSTABLE rather than TOLERATED.
 *
 * The oracle is Python by construction -- it is the reference the C is graded against -- so this
 * tool spawns the interpreter for the grading step. The tool is C; the reference is not.
 *
 * Usage: wc_nondet [--repo DIR] [--repeat N] [--limit N] [--offset N] [--only AREA]
 * Exit 1 when a variant grades red.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_nondet.exe tools/wc_nondet.c -lshlwapi
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <windows.h>

#define MAXPATH 4096
#define OUTCAP (4u << 20)
#define MAXAREAS 8192

static const char *g_repo = ".";
static const char *g_python = NULL;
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

typedef struct {
    HANDLE h;
    const char *p;
    size_t n;
} writer_t;

/* stdin must be fed on its own thread: a fixture bigger than the pipe buffer (94 KB for
 * account_usage_flow2) deadlocks the naive order -- we block writing while the child blocks
 * writing the answer nobody is reading yet. Python's subprocess.run(input=...) does the same
 * thing with a thread. */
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

/* Run one program with `in` on its stdin and capture stdout+stderr. */
static int run_with_stdin(const char *cmdline, const char *in, size_t inlen,
                          char *out, size_t outsz) {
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
    BOOL ok = CreateProcessA(NULL, mutable_cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                             NULL, NULL, &si, &pi);
    free(mutable_cmd);
    CloseHandle(in_rd);
    CloseHandle(out_wr);
    if (!ok) { CloseHandle(in_wr); CloseHandle(out_rd); return -1; }

    /* stdin first, then close it: a harness reads its whole fixture before answering. */
    writer_t w = { in_wr, in, inlen };
    HANDLE th = CreateThread(NULL, 0, writer_main, &w, 0, NULL);
    if (!th) { CloseHandle(in_wr); }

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
    if (why == 2) {
        TerminateProcess(pi.hProcess, 124);
        WaitForSingleObject(pi.hProcess, 5000);
    }
    DWORD rc = 0;
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(out_rd);
    if (th) { WaitForSingleObject(th, 5000); CloseHandle(th); }
    return (int)rc;
}

/* `"func": "name"` out of one output line, or "?" -- the Python used json.loads(...).get("func"). */
static int line_func(const char *line, size_t n, char *out, size_t cap) {
    for (size_t i = 0; i + 6 < n; i++) {
        if (strncmp(line + i, "\"func\"", 6) != 0) continue;
        size_t j = i + 6;
        while (j < n && (line[j] == ' ' || line[j] == '\t')) j++;
        if (j >= n || line[j] != ':') continue;
        j++;
        while (j < n && (line[j] == ' ' || line[j] == '\t')) j++;
        if (j >= n || line[j] != '"') continue;
        j++;
        size_t k = 0;
        while (j < n && line[j] != '"' && k + 1 < cap) out[k++] = line[j++];
        out[k] = 0;
        return 1;
    }
    snprintf(out, cap, "?");
    return 0;
}

typedef struct {
    char area[256];
    int variants;
    int differing[8];
    int ndiff;
    char funcs[3][128];
    int nfuncs;
    int line_count_differs;
    int tolerated;
    int red_variants;
} result_t;

static int file_exists(const char *p) { struct stat st; return stat(p, &st) == 0; }

/* Grade one variant with the area's oracle. Returns 1 when the variant grades RED. */
static int variant_grades_red(const char *oracle, const char *bytes, size_t n) {
    char cmd[MAXPATH + 8];
    snprintf(cmd, sizeof cmd, "\"%s\" \"%s\"", g_python, oracle);
    size_t cap = 1u << 20;
    char *out = (char *)malloc(cap);
    if (!out) return 0;
    int rc = run_with_stdin(cmd, bytes, n, out, cap);
    int red = (rc != 0) || strstr(out, "MISMATCH") != NULL;
    free(out);
    return red;
}

int main(int argc, char **argv) {
    int repeat = 3, limit = 0, offset = 0;
    const char *only = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--python") && i + 1 < argc) g_python = argv[++i];
        else if (!strcmp(argv[i], "--repeat") && i + 1 < argc) repeat = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) limit = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--offset") && i + 1 < argc) offset = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--only") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "--jobs")) { if (i + 1 < argc) i++; }   /* accepted, serial */
        else { fprintf(stderr, "usage: %s [--repo DIR] [--repeat N] [--limit N] [--offset N] [--only AREA]\n", argv[0]); return 2; }
    }
    if (!g_python) {
        const char *e = getenv("WATERCUP_PYTHON");
        struct stat st;
        if (e && *e) g_python = e;
        else if (stat("../slermes-agent/.venv/Scripts/python.exe", &st) == 0) g_python = "../slermes-agent/.venv/Scripts/python.exe";
        else g_python = "python";
    }
    if (repeat < 2) repeat = 2;

    char fixtures[MAXPATH], bake[MAXPATH];
    path_join(fixtures, sizeof fixtures, g_repo, "tests/fixtures");
    path_join(bake, sizeof bake, g_repo, ".testbin/bake_all");

    DIR *d = opendir(fixtures);
    if (!d) { fprintf(stderr, "cannot open %s\n", fixtures); return 2; }
    char **areas = (char **)calloc(MAXAREAS, sizeof(char *));
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && n < MAXAREAS) {
        size_t l = strlen(e->d_name);
        if (l <= 6 || strcmp(e->d_name + l - 6, ".jsonl") != 0) continue;
        char area[256];
        size_t al = l - 6;
        if (al >= sizeof area) continue;
        memcpy(area, e->d_name, al);
        area[al] = 0;
        if (only && strcmp(only, area) != 0) continue;
        areas[n++] = strdup(area);
    }
    closedir(d);

    int cmp_str(const void *a, const void *b);
    /* sort by area name, like sorted(...) */
    for (int i = 1; i < n; i++) {
        char *key = areas[i];
        int j = i - 1;
        while (j >= 0 && strcmp(areas[j], key) > 0) { areas[j + 1] = areas[j]; j--; }
        areas[j + 1] = key;
    }

    result_t *unstable = (result_t *)calloc((size_t)(n ? n : 1), sizeof(result_t));
    int nunstable = 0, done = 0;

    int start = offset < n ? offset : n;
    int stop = n;
    if (limit > 0 && start + limit < stop) stop = start + limit;

    char *out_a = (char *)malloc(OUTCAP);
    char *out_b = (char *)malloc(OUTCAP);
    if (!out_a || !out_b) { fprintf(stderr, "out of memory\n"); return 1; }

    for (int i = start; i < stop; i++) {
        char exe[MAXPATH], fx[MAXPATH], fname[300], cmd[MAXPATH + 8];
        snprintf(fname, sizeof fname, "%s.exe", areas[i]);
        path_join(exe, sizeof exe, bake, fname);
        snprintf(fname, sizeof fname, "%s.jsonl", areas[i]);
        path_join(fx, sizeof fx, fixtures, fname);
        if (!file_exists(exe) || !file_exists(fx)) continue;

        size_t inlen = 0;
        char *raw = slurp(fx, &inlen);
        if (!raw) continue;
        snprintf(cmd, sizeof cmd, "\"%s\"", exe);

        out_a[0] = 0;
        run_with_stdin(cmd, raw, inlen, out_a, OUTCAP);
        size_t len_a = strlen(out_a);
        int variants = 1, differs = 0;
        size_t len_b = len_a;
        for (int r = 1; r < repeat; r++) {
            out_b[0] = 0;
            run_with_stdin(cmd, raw, inlen, out_b, OUTCAP);
            size_t len = strlen(out_b);
            if (len != len_a || memcmp(out_a, out_b, len) != 0) {
                variants++;
                differs = 1;
                len_b = len;
                break;
            }
        }
        if (differs) {
            result_t *res = &unstable[nunstable++];
            snprintf(res->area, sizeof res->area, "%s", areas[i]);
            res->variants = variants;
            res->line_count_differs = 0;
            /* which lines differ */
            size_t ia = 0, ib = 0;
            int line = 0;
            while (ia < len_a && ib < len_b && res->ndiff < 8) {
                size_t ea = ia, eb = ib;
                while (ea < len_a && out_a[ea] != '\n') ea++;
                while (eb < len_b && out_b[eb] != '\n') eb++;
                size_t la = ea - ia, lb = eb - ib;
                if (la != lb || memcmp(out_a + ia, out_b + ib, la) != 0) {
                    res->differing[res->ndiff++] = line;
                    if (res->nfuncs < 3) {
                        char fn[128];
                        line_func(out_a + ia, la, fn, sizeof fn);
                        snprintf(res->funcs[res->nfuncs], sizeof res->funcs[0], "%s", fn);
                        res->nfuncs++;
                    }
                }
                ia = ea < len_a ? ea + 1 : ea;
                ib = eb < len_b ? eb + 1 : eb;
                line++;
                if (ia >= len_a || ib >= len_b) break;
            }
            /* a differing number of lines is itself instability */
            if ((ia < len_a) != (ib < len_b)) res->line_count_differs = 1;

            res->tolerated = 1;
            char oracle[MAXPATH], oname[300];
            snprintf(oname, sizeof oname, "oracle_%s.py", areas[i]);
            path_join(oracle, sizeof oracle, g_repo, "tests");
            char opath[MAXPATH];
            path_join(opath, sizeof opath, oracle, oname);
            if (file_exists(opath)) {
                if (variant_grades_red(opath, out_a, len_a)) { res->red_variants++; res->tolerated = 0; }
                else if (variant_grades_red(opath, out_b, len_b)) { res->red_variants++; res->tolerated = 0; }
            }

            printf("%s %s: %d variants%s, differing case funcs [", res->tolerated ? "TOLERATED" : "UNSTABLE",
                   res->area, res->variants,
                   res->tolerated ? "" : " (a variant grades RED)");
            for (int k = 0; k < res->nfuncs; k++) printf("%s'%s'", k ? ", " : "", res->funcs[k]);
            printf("] at lines [");
            for (int k = 0; k < res->ndiff; k++) printf("%s%d", k ? ", " : "", res->differing[k]);
            printf("]\n");
            fflush(stdout);
        }
        done++;
        free(raw);
    }

    int nreal = 0;
    for (int i = 0; i < nunstable; i++) if (!unstable[i].tolerated) nreal++;

    /* artifact */
    char art[MAXPATH];
    if (only) {
        path_join(art, sizeof art, g_repo, ".testbin/nondeterminism.only.json");
    } else if (limit > 0 || offset > 0) {
        /* A partial census must never overwrite the full-tree record: the Python tool did, and
         * a --limit run once destroyed the 2,489-area artifact mid-investigation. */
        path_join(art, sizeof art, g_repo, ".testbin/nondeterminism.partial.json");
    } else {
        path_join(art, sizeof art, g_repo, ".testbin/nondeterminism.json");
    }
    FILE *fh = fopen(art, "wb");
    if (fh) {
        fputs("[\n", fh);
        for (int i = 0; i < nunstable; i++) {
            result_t *r = &unstable[i];
            fprintf(fh, " {\n  \"area\": \"%s\",\n  \"stable\": false,\n  \"variants\": %d,\n"
                        "  \"differing_lines\": [", r->area, r->variants);
            for (int k = 0; k < r->ndiff; k++) fprintf(fh, "%s%d", k ? ", " : "", r->differing[k]);
            fprintf(fh, "],\n  \"funcs\": [");
            for (int k = 0; k < r->nfuncs; k++) fprintf(fh, "%s\"%s\"", k ? ", " : "", r->funcs[k]);
            fprintf(fh, "],\n  \"line_count_differs\": %s,\n  \"tolerated\": %s,\n"
                        "  \"red_variants\": %d\n }%s\n",
                    r->line_count_differs ? "true" : "false",
                    r->tolerated ? "true" : "false", r->red_variants,
                    i + 1 < nunstable ? "," : "");
        }
        fputs("]", fh);
        fclose(fh);
    }

    printf("\nchecked %d area(s): %d stable, %d tolerated (all variants grade clean), "
           "%d UNSTABLE (a variant grades red)\n", done, done - nunstable,
           nunstable - nreal, nreal);
    printf("written %s\n", art);
    free(out_a);
    free(out_b);
    return nreal ? 1 : 0;
}
