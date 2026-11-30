/* sweep.c -- native wave runner for the watercup ledger.
 *
 * Why this exists: a warm sweep is dominated by starting one CPython interpreter per area (~0.10-0.12 s of a ~0.13 s
 * area), and the interpreter exists only to recompute an answer that does not change unless the PORT, the ORACLE or the
 * FIXTURE changes. Bazel keys a cached test result on a content hash of the binary, inputs, flags and environment and
 * replays it without launching anything; this does the same for the oracle answers:
 *
 *   expectation key = (exe size+mtime, oracle sha-of-size+mtime, fixture size+mtime)
 *
 * When the key still matches, the sweep runs the HARNESS natively, compares its stdout to the recorded oracle stdout,
 * and reports MATCH/DIVERGE with no Python at all. When the key no longer matches it reports NEEDS_PYTHON, because an
 * answer computed for a different binary proves nothing -- that area is re-recorded and re-graded by the Python ledger.
 *
 * Usage:
 *   sweep.exe --expected DIR --fixtures DIR --bin DIR [--jobs N] [--area NAME]... [--list FILE]
 *
 * Output: one line per area, "VERDICT<TAB>area<TAB>detail", and a final summary to stderr.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_AREAS 4096
#define MAX_PATH_LEN 1024

typedef struct {
    char area[256];
    char verdict[24];
    char detail[160];
} result_t;

typedef struct {
    const char *expected_dir;
    const char *fixtures_dir;
    const char *bin_dir;
    const char *tests_dir;
    char (*areas)[256];
    int n_areas;
    volatile LONG next;
    result_t *results;
} ctx_t;

static void die(const char *msg)
{
    fprintf(stderr, "sweep: %s (GetLastError=%lu)\n", msg, (unsigned long)GetLastError());
    exit(2);
}

/* Read a whole file. Returns NULL when it does not exist. */
static char *slurp(const char *path, size_t *out_len)
{
    FILE *fh = fopen(path, "rb");
    if (!fh) return NULL;
    if (fseek(fh, 0, SEEK_END) != 0) { fclose(fh); return NULL; }
    long n = ftell(fh);
    if (n < 0) { fclose(fh); return NULL; }
    rewind(fh);
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(fh); return NULL; }
    size_t got = fread(buf, 1, (size_t)n, fh);
    fclose(fh);
    buf[got] = '\0';
    if (out_len) *out_len = got;
    return buf;
}

/* "size:mtime" -- a cheap content proxy. A rewrite that keeps both size and mtime is the one case this misses, and the
 * Python recorder stores a real sha256 in the same line for the audits that need certainty. */
static void sig_of(const char *path, char *out, size_t out_sz)
{
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &fa)) {
        snprintf(out, out_sz, "missing");
        return;
    }
    unsigned long long size = ((unsigned long long)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
    unsigned long long ticks = ((unsigned long long)fa.ftLastWriteTime.dwHighDateTime << 32)
                             | fa.ftLastWriteTime.dwLowDateTime;
    snprintf(out, out_sz, "%llu:%llu", size, ticks);
}

/* Strip CR so a Windows text-mode pipe and an in-memory buffer compare equal. */
static size_t normalise(const char *src, size_t len, char *dst, size_t dst_sz)
{
    size_t o = 0;
    for (size_t i = 0; i < len && o + 1 < dst_sz; i++) {
        if (src[i] == '\r') continue;
        dst[o++] = src[i];
    }
    dst[o] = '\0';
    return o;
}

/* Run "<exe> < fixture > tmp" with file redirection (no pipes, so no deadlock, and the OS does the copying). */
/* A sandboxed area needs HOME/SLERMES_HOME/USERPROFILE pointed at a private directory BEFORE the harness runs: the
 * oracle guards itself and creates prof/ and prof/sub/ at import, and the harness resolves paths against whatever home it
 * is given. Until now the C driver refused these areas and deferred to the Python ledger. Passing an explicit
 * environment block is the whole difference. */
static int run_harness_inner(const char *exe, const char *fixture, const char *out_path, DWORD *exit_code,
                             char *envblk);

static void mkdirs(const char *path)
{
    char tmp[MAX_PATH_LEN];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *q = tmp + 3; *q; q++) {
        if (*q == '\\' || *q == '/') {
            char c = *q;
            *q = 0;
            CreateDirectoryA(tmp, NULL);
            *q = c;
        }
    }
    CreateDirectoryA(tmp, NULL);
}

static char *sandbox_env_block(const char *home)
{
    char *src = GetEnvironmentStringsA();
    if (!src) return NULL;
    size_t cap = 4096, used = 0;
    char *blk = (char *)malloc(cap);
    if (!blk) { FreeEnvironmentStringsA(src); return NULL; }
    static const char *drop[] = { "HOME", "SLERMES_HOME", "USERPROFILE" };
    for (const char *p = src; *p; p += strlen(p) + 1) {
        int skip = 0;
        for (size_t d = 0; d < sizeof(drop) / sizeof(drop[0]); d++) {
            size_t n = strlen(drop[d]);
            if (strncmp(p, drop[d], n) == 0 && p[n] == '=') { skip = 1; break; }
        }
        if (skip) continue;
        size_t n = strlen(p) + 1;
        if (used + n + 256 > cap) {
            cap *= 2;
            char *nb = (char *)realloc(blk, cap);
            if (!nb) { free(blk); FreeEnvironmentStringsA(src); return NULL; }
            blk = nb;
        }
        memcpy(blk + used, p, n);
        used += n;
    }
    FreeEnvironmentStringsA(src);
    const char *vars[] = { "HOME", "SLERMES_HOME", "USERPROFILE" };
    for (size_t i = 0; i < 3; i++) {
        int n = snprintf(blk + used, cap - used, "%s=%s", vars[i], home);
        if (n > 0) used += (size_t)n + 1;
    }
    blk[used] = 0;                      /* double NUL terminates the block */
    return blk;
}

static int run_harness_env(const char *exe, const char *fixture, const char *out_path, DWORD *exit_code,
                           const char *home)
{
    char *envblk = NULL;
    if (home) {
        mkdirs(home);
        char sub[MAX_PATH_LEN];
        snprintf(sub, sizeof(sub), "%s\\prof\\sub", home);
        mkdirs(sub);
        envblk = sandbox_env_block(home);
    }
    int ok_run = run_harness_inner(exe, fixture, out_path, exit_code, envblk);
    free(envblk);
    return ok_run;
}

static int run_harness_inner(const char *exe, const char *fixture, const char *out_path, DWORD *exit_code,
                             char *envblk)
{
    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    HANDLE h_in = CreateFileA(fixture, GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (h_in == INVALID_HANDLE_VALUE) return 0;
    HANDLE h_out = CreateFileA(out_path, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (h_out == INVALID_HANDLE_VALUE) { CloseHandle(h_in); return 0; }

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = h_in;
    si.hStdOutput = h_out;
    /* stderr goes to the NUL DEVICE, not to INVALID_HANDLE_VALUE. Handing a child an invalid std handle makes the CRT
     * fault the moment anything writes to stderr: w24_products_7eaca0 died with 0xC0000005 under this driver while the
     * same binary returned 0 when run from a shell. */
    HANDLE h_err = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    si.hStdError = (h_err == INVALID_HANDLE_VALUE) ? h_out : h_err;
    ZeroMemory(&pi, sizeof(pi));

    char cmd[MAX_PATH_LEN];
    snprintf(cmd, sizeof(cmd), "\"%.*s\"", (int)sizeof(cmd) - 3, exe);   /* quoted: a path with spaces is still one argv */
    BOOL ok = CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, envblk, NULL, &si, &pi);
    CloseHandle(h_in);
    CloseHandle(h_out);
    if (h_err != INVALID_HANDLE_VALUE) CloseHandle(h_err);
    if (!ok) return 0;
    WaitForSingleObject(pi.hProcess, 120000);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    *exit_code = code;
    return 1;
}

/* Expectation file: "sig=<exe sig>\nrc=<n>\n--stdout--\n<stdout bytes>" */
typedef struct {
    char exe_sig[96];
    char oracle_sig[96];
    char fixture_sig[96];
    int sandbox;
    int volatile_area;
    int rc;
    const char *body;
    size_t body_len;
} expect_t;

static int load_expected(const char *path, expect_t *e)
{
    size_t len = 0;
    char *raw = slurp(path, &len);
    if (!raw) return 0;
    e->exe_sig[0] = '\0';
    e->rc = 0;
    const char *p = raw;
    while (p && *p) {
        if (strncmp(p, "sig=", 4) == 0) {
            const char *nl = strchr(p, '\n');
            size_t n = nl ? (size_t)(nl - p - 4) : strlen(p + 4);
            if (n >= sizeof(e->exe_sig)) n = sizeof(e->exe_sig) - 1;
            memcpy(e->exe_sig, p + 4, n);
            e->exe_sig[n] = '\0';
        } else if (strncmp(p, "fixture=", 8) == 0) {
            const char *nl = strchr(p, '\n');
            size_t n = nl ? (size_t)(nl - p - 8) : strlen(p + 8);
            if (n >= sizeof(e->fixture_sig)) n = sizeof(e->fixture_sig) - 1;
            memcpy(e->fixture_sig, p + 8, n);
            e->fixture_sig[n] = '\0';
        } else if (strncmp(p, "oracle=", 7) == 0) {
            const char *nl = strchr(p, '\n');
            size_t n = nl ? (size_t)(nl - p - 7) : strlen(p + 7);
            if (n >= sizeof(e->oracle_sig)) n = sizeof(e->oracle_sig) - 1;
            memcpy(e->oracle_sig, p + 7, n);
            e->oracle_sig[n] = '\0';
        } else if (strncmp(p, "sandbox=", 8) == 0) {
            e->sandbox = atoi(p + 8);
        } else if (strncmp(p, "volatile=", 9) == 0) {
            e->volatile_area = atoi(p + 9);
        } else if (strncmp(p, "rc=", 3) == 0) {
            e->rc = atoi(p + 3);
        } else if (strncmp(p, "--stdout--\n", 11) == 0) {
            e->body = p + 11;
            e->body_len = len - (size_t)(e->body - raw);
            return 1;                       /* keep `raw` alive: body points into it */
        }
        const char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
    }
    free(raw);
    return 0;
}

static void set_result(ctx_t *c, int i, const char *verdict, const char *detail)
{
    snprintf(c->results[i].verdict, sizeof(c->results[i].verdict), "%s", verdict);
    /* Bounded on purpose: snprintf truncates safely, and the explicit precision stops -Wformat-truncation from
     * suggesting the caller's `detail` might not fit (it often is an exe path of MAX_PATH_LEN). */
    snprintf(c->results[i].detail, sizeof(c->results[i].detail), "%.*s",
             (int)sizeof(c->results[i].detail) - 1, detail);
}

static void grade_one(ctx_t *c, int i)
{
    char exe[MAX_PATH_LEN], fixture[MAX_PATH_LEN], exp_path[MAX_PATH_LEN], out_tmp[MAX_PATH_LEN];
    snprintf(exe, sizeof(exe), "%s\\%s.exe", c->bin_dir, c->areas[i]);
    snprintf(fixture, sizeof(fixture), "%s\\%s.jsonl", c->fixtures_dir, c->areas[i]);
    snprintf(exp_path, sizeof(exp_path), "%s\\%s.expected", c->expected_dir, c->areas[i]);
    snprintf(out_tmp, sizeof(out_tmp), "%s\\%s.out.%lu", c->expected_dir, c->areas[i],
             (unsigned long)GetCurrentThreadId());

    char exe_sig[96];
    sig_of(exe, exe_sig, sizeof(exe_sig));
    if (strcmp(exe_sig, "missing") == 0) { set_result(c, i, "NO_BINARY", exe); return; }

    char fixture_sig[96];
    sig_of(fixture, fixture_sig, sizeof(fixture_sig));

    expect_t e;
    ZeroMemory(&e, sizeof(e));
    if (!load_expected(exp_path, &e)) { set_result(c, i, "NEEDS_PYTHON", "no expectation recorded"); return; }
    if (strcmp(e.exe_sig, exe_sig) != 0) {
        set_result(c, i, "NEEDS_PYTHON", "binary changed since the expectation was recorded");
        return;
    }
    /* The oracle is part of the key too: an oracle edit must never replay an old verdict. */
    char oracle_path[MAX_PATH_LEN], oracle_sig[96];
    snprintf(oracle_path, sizeof(oracle_path), "%s\\oracle_%s.py", c->tests_dir, c->areas[i]);
    sig_of(oracle_path, oracle_sig, sizeof(oracle_sig));
    if (e.oracle_sig[0] && strcmp(e.oracle_sig, oracle_sig) != 0) {
        set_result(c, i, "NEEDS_PYTHON", "oracle changed since the expectation was recorded");
        return;
    }
    /* The FIXTURE is part of the key. Without it, appending 104 cases to context_flow.jsonl replayed the 13-case
     * expectation and the sweep reported a 68,428-byte answer as diverging from a 1,526-byte record -- a stale cache
     * dressed as a port defect. A missing key is not a pass either. */
    char fixture_path[MAX_PATH_LEN];
    snprintf(fixture_path, sizeof(fixture_path), "%s\\%s.jsonl", c->fixtures_dir, c->areas[i]);
    char fix_sig[96];
    sig_of(fixture_path, fix_sig, sizeof(fix_sig));
    if (!e.fixture_sig[0] || strcmp(e.fixture_sig, fix_sig) != 0) {
        set_result(c, i, "NEEDS_PYTHON", "fixture changed (or was never keyed) since the expectation was recorded");
        return;
    }
    if (0) {
        set_result(c, i, "NEEDS_PYTHON", "area needs a sandbox HOME; the Python ledger owns it");
        return;
    }
    if (e.volatile_area) {
        /* Recorded twice a second apart and the answers differed: the output carries a clock (an "expires_at" epoch, a
         * temp path, a duration). A recorded expectation cannot pin that, so the Python ledger keeps the verdict. */
        set_result(c, i, "NEEDS_PYTHON", "volatile output (clock/path dependent)");
        return;
    }

    DWORD rc = 1;
    char home[MAX_PATH_LEN];
    const char *home_p = NULL;
    if (e.sandbox) {
        /* ABSOLUTE. The recorder (python) passes an absolute home, and $SLERMES_HOME is expanded into the answer, so a
         * relative ".testbin\\bake_all\\home\\x" produced different bytes than the recorded
         * "C:\\Users\\...\\.testbin\\bake_all\\home\\x" -- six areas "diverged" on nothing but path spelling. */
        char rel[MAX_PATH_LEN];
        snprintf(rel, sizeof(rel), "%s\\home\\%s", c->bin_dir, c->areas[i]);
        if (!GetFullPathNameA(rel, (DWORD)sizeof(home), home, NULL))
            snprintf(home, sizeof(home), "%s", rel);
        home_p = home;
    }
    if (getenv("SLERMES_SWEEP_DEBUG"))
        fprintf(stderr, "DEBUG area=%s sandbox=%d volatile=%d home=%s\n", c->areas[i], e.sandbox,
                e.volatile_area, home_p ? home_p : "(inherit)");
    if (!run_harness_env(exe, fixture, out_tmp, &rc, home_p)) { set_result(c, i, "SPAWN_FAIL", exe); return; }
    size_t got_len = 0;
    char *got = slurp(out_tmp, &got_len);
    DeleteFileA(out_tmp);                 /* always: a leaked .out.<tid> per failing area fills .testbin over a wave */
    if (!got) { set_result(c, i, "NO_OUTPUT", "harness wrote nothing"); return; }

    /* A CRASH is retried once before it counts as a divergence. w24_products_7eaca0 died with 0xC0000005 in one 8-thread
     * wave and then ran 36 times clean (serial and 8-way), so a single transient fault is not evidence about the port --
     * but a crash that repeats is, and it says so. */
    if (e.rc == 0 && (int)rc != 0) {
        DWORD rc2 = 1;
        if (run_harness_env(exe, fixture, out_tmp, &rc2, home_p) && rc2 == 0) {
            size_t l2 = 0;
            char *g2 = slurp(out_tmp, &l2);
            if (g2) { free(got); got = g2; got_len = l2; rc = rc2; }
        }
        DeleteFileA(out_tmp);
    }

    /* Size the buffer from the DATA. A fixed 4 MiB cap silently truncated every large area and reported it as a stdout
     * divergence at byte 4194303 -- six areas "differed" only because their real output is 8-29 MB. */
    char *norm = (char *)malloc(got_len + 1);
    if (!norm) { free(got); set_result(c, i, "OOM", ""); return; }
    size_t n = normalise(got, got_len, norm, got_len + 1);
    free(got);

    if ((int)rc != e.rc) {
        char d[128];
        snprintf(d, sizeof(d), "rc %d vs expected %d", (int)rc, e.rc);
        set_result(c, i, "DIVERGE", d);
    } else if (n != e.body_len || memcmp(norm, e.body, n) != 0) {
        char d[160];
        size_t k = 0;
        while (k < n && k < e.body_len && norm[k] == e.body[k]) k++;
        snprintf(d, sizeof(d), "stdout differs at byte %zu (got %zu B, expected %zu B)", k, n, e.body_len);
        set_result(c, i, "DIVERGE", d);
    } else {
        set_result(c, i, "MATCH", "");
    }
    free(norm);
}

static DWORD WINAPI worker(LPVOID arg)
{
    ctx_t *c = (ctx_t *)arg;
    for (;;) {
        LONG i = InterlockedIncrement(&c->next) - 1;
        if (i >= c->n_areas) break;
        grade_one(c, (int)i);
    }
    return 0;
}

static int add_area(ctx_t *c, const char *name)
{
    if (c->n_areas >= MAX_AREAS) return 0;
    snprintf(c->areas[c->n_areas], 256, "%s", name);
    c->n_areas++;
    return 1;
}

/* Every *.expected file names an area, so the driver does not need to know how areas are discovered elsewhere. */
static void discover(ctx_t *c)
{
    char pattern[MAX_PATH_LEN];
    snprintf(pattern, sizeof(pattern), "%s\\*.expected", c->expected_dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        char name[256];
        snprintf(name, sizeof(name), "%.*s", (int)sizeof(name) - 1, fd.cFileName);  /* MAX_PATH_LEN - 1 vs 256 */
        char *dot = strstr(name, ".expected");
        if (dot) *dot = '\0';
        add_area(c, name);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

int main(int argc, char **argv)
{
    ctx_t c;
    ZeroMemory(&c, sizeof(c));
    c.expected_dir = ".testbin\\expected";
    c.fixtures_dir = "tests\\fixtures";
    c.bin_dir = ".testbin\\bake_all";
    c.tests_dir = "tests";
    int jobs = 8;
    const char *list_file = NULL;

    /* Allocate BEFORE the argument loop: --area appends into c.areas, and this file segfaulted by calling add_area()
     * against a NULL array because the calloc sat after the parse. */
    c.areas = (char(*)[256])calloc(MAX_AREAS, 256);
    c.results = (result_t *)calloc(MAX_AREAS, sizeof(result_t));
    if (!c.areas || !c.results) die("out of memory");

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--expected") == 0 && i + 1 < argc) c.expected_dir = argv[++i];
        else if (strcmp(argv[i], "--fixtures") == 0 && i + 1 < argc) c.fixtures_dir = argv[++i];
        else if (strcmp(argv[i], "--bin") == 0 && i + 1 < argc) c.bin_dir = argv[++i];
        else if (strcmp(argv[i], "--tests") == 0 && i + 1 < argc) c.tests_dir = argv[++i];
        else if (strcmp(argv[i], "--jobs") == 0 && i + 1 < argc) jobs = atoi(argv[++i]);
        else if (strcmp(argv[i], "--list") == 0 && i + 1 < argc) list_file = argv[++i];
        else if (strcmp(argv[i], "--area") == 0 && i + 1 < argc) {
            if (!add_area(&c, argv[++i])) die("too many --area");
        }
    }

    if (list_file) {
        size_t len = 0;
        char *raw = slurp(list_file, &len);
        if (!raw) die("cannot read --list");
        for (char *line = strtok(raw, "\r\n"); line; line = strtok(NULL, "\r\n")) {
            if (*line && !add_area(&c, line)) die("too many areas in --list");
        }
        free(raw);
    } else if (c.n_areas == 0) {
        discover(&c);
    }
    if (c.n_areas == 0) { fprintf(stderr, "sweep: no areas\n"); return 2; }
    if (jobs < 1) jobs = 1;

    LARGE_INTEGER freq, t0, t1;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    HANDLE *threads = (HANDLE *)calloc((size_t)jobs, sizeof(HANDLE));
    if (!threads) die("out of memory");
    for (int i = 0; i < jobs; i++) {
        threads[i] = CreateThread(NULL, 0, worker, &c, 0, NULL);
        if (!threads[i]) die("CreateThread");
    }
    WaitForMultipleObjects((DWORD)jobs, threads, TRUE, INFINITE);
    for (int i = 0; i < jobs; i++) CloseHandle(threads[i]);
    free(threads);

    QueryPerformanceCounter(&t1);
    double secs = (double)(t1.QuadPart - t0.QuadPart) / (double)freq.QuadPart;

    int match = 0, diverge = 0, needs = 0, other = 0;
    for (int i = 0; i < c.n_areas; i++) {
        const char *v = c.results[i].verdict;
        if (strcmp(v, "MATCH") == 0) match++;
        else if (strcmp(v, "DIVERGE") == 0) diverge++;
        else if (strcmp(v, "NEEDS_PYTHON") == 0) needs++;
        else other++;
        printf("%s\t%s\t%s\n", v, c.areas[i], c.results[i].detail);
    }
    fprintf(stderr,
            "ran %d area(s) in %.1fs (%.3fs/area, %d thread(s))\n"
            "  MATCH=%d DIVERGE=%d NEEDS_PYTHON=%d OTHER=%d\n",
            c.n_areas, secs, secs / (double)c.n_areas, jobs, match, diverge, needs, other);
    fflush(stdout);
    return diverge ? 1 : 0;
}
