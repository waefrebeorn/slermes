/* wc_audits.c -- run every watercup audit and say which ones are dead.
 *
 * The audits are the instruments the whole port is judged with, and nothing checks the
 * instruments. Two of the three replaced this session had never produced a census on this tree:
 * audit_case_breadth.py and audit_double_encoded.py both raise AttributeError on the first fixture
 * line that is `null`. A dead audit is worse than a missing one -- it sits in the tree looking like
 * coverage.
 *
 * Each script is run once with a wall-clock cap, its output captured to its own log, and the run
 * classified:
 *
 *   OK        exit 0, no traceback
 *   CRASH     a Python traceback anywhere in the output
 *   TIMEOUT   still running at the cap, killed
 *   RC<n>     exited non-zero without a traceback
 *
 * The child is spawned with CreateProcess and its stdout/stderr handle IS the log file, so no
 * shell is involved: system() + cmd.exe was measured failing here with "The filename, directory
 * name, or volume label syntax is incorrect." on a command line that reads perfectly well.
 *
 * Usage:
 *   wc_audits --python C:/path/to/python.exe [--repo DIR] [--cap SECONDS] [--logs DIR]
 *             [--only PREFIX] [--dry]
 *
 * THE AUDITS ARE NOT READ-ONLY. Measured: a full fleet run rewrote 380 files under
 * tests/fixtures -- 180 insertions and 180 deletions in a single .jsonl -- because several audits
 * refixture the areas they examine. Run the fleet with a clean tree and read the git-diff line this
 * tool prints at the end; if it is not zero, the run changed something and you decide what to keep.
 *
 * Exit 0 unless something CRASHed or TIMEOUTed (exit 1), so a gate can watch the fleet.
 *
 * Build (winlibs, from the repo root):
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -o tests/watercup/build/wc_audits.exe tools/wc_audits.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#endif

#define MAXPATH 4096
#define MAXROWS 512
#define MAXLOG (4 << 20)

static const char *g_repo = ".";
static const char *g_python = NULL;
static const char *g_logs = ".";
static const char *g_only = NULL;
static int g_cap = 60;   /* standing order: one invocation <= 60 s */
static int g_dry = 0;

static const char *PREFIXES[] = { "audit_", "diagnose_", "sweep_", "locate_", "consolidate_",
                                  "poison_", "verify_", "object_", "test_run_", 0 };

typedef struct {
    char name[128];
    int rc;
    int secs;
    char verdict[16];
    char detail[120];
} row_t;

static row_t g_rows[MAXROWS];
static int g_nrows;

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

static int matches_prefix(const char *name) {
    for (int i = 0; PREFIXES[i]; i++) {
        size_t l = strlen(PREFIXES[i]);
        if (strncmp(name, PREFIXES[i], l) != 0) continue;
        if (g_only && strncmp(name, g_only, strlen(g_only)) != 0) return 0;
        return 1;
    }
    return 0;
}

#ifdef _WIN32
static void mkdir_p(const char *path) {
    char tmp[MAXPATH];
    snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p != '/' && *p != 92) continue;
        char keep = *p;
        *p = 0;
        mkdir(tmp);
        *p = keep;
    }
    mkdir(tmp);
}

/* Run the script with stdout+stderr on the log file. Returns the exit code; -1 when killed. */
static int run_child(const char *exe, const char *script, const char *logfile, int cap,
                     int *timed_out) {
    SECURITY_ATTRIBUTES sa;
    memset(&sa, 0, sizeof sa);
    sa.nLength = sizeof sa;
    sa.bInheritHandle = TRUE;

    HANDLE h = CreateFileA(logfile, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return -2;

    /* Some audits need an argument to do anything; run them bare and they exit 2 on argparse usage
     * and get filed as dead instruments. object_manifest.py --check reports 4,946 checked, 80 stale,
     * 178 rebuilt, 92 missing -- none of which the runner could see. */
    const char *extra = "";
    size_t sl = strlen(script);
    if (sl > 18 && !strcmp(script + sl - 18, "object_manifest.py")) extra = " --check";

    char cmdline[8192];
    snprintf(cmdline, sizeof cmdline, "\"%s\" \"%s\"%s", exe, script, extra);

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = h;
    si.hStdError = h;
    si.hStdInput = NULL;

    *timed_out = 0;
    if (!CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(h);
        return -3;
    }
    DWORD waited = WaitForSingleObject(pi.hProcess, (DWORD)cap * 1000u);
    if (waited == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 91);
        WaitForSingleObject(pi.hProcess, 10000);
        *timed_out = 1;
    }
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(h);
    return (int)code;
}
#endif

static char *slurp(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n < 0) { fclose(f); return NULL; }
    if (n > MAXLOG) n = MAXLOG;
    rewind(f);
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[got] = 0;
    if (out_len) *out_len = got;
    return buf;
}

/* the last exception line in the log, trimmed */
static void extract_detail(const char *log, char *out, size_t cap) {
    out[0] = 0;
    char *text = slurp(log, NULL);
    if (!text) return;
    const char *best = NULL;
    char *save = text;
    while (*save) {
        char *line = save;
        char *nl = strchr(save, '\n');
        if (nl) { *nl = 0; save = nl + 1; } else save += strlen(save);
        const char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (p != line && *p) continue;            /* indented: part of the stack */
        if (!strstr(p, "Error") && !strstr(p, "Exception") && !strstr(p, "error:")) continue;
        best = p;
    }
    if (best) {
        size_t n = strlen(best);
        if (n >= cap) n = cap - 1;
        memcpy(out, best, n);
        out[n] = 0;
        for (size_t i = 0; i < n; i++) if (out[i] == 13) out[i] = ' ';
    }
    free(text);
}

/* `git status --porcelain` for the repo, or NULL when git is unavailable. The audits write to the
 * tree (see the header), so the fleet run has to be able to say whether it did. */
static char *git_status(const char *repo) {
    char cmd[MAXPATH + 64];
    snprintf(cmd, sizeof cmd, "git -C \"%s\" status --porcelain 2>NUL", repo);
    FILE *p = _popen(cmd, "r");
    if (!p) return NULL;
    size_t cap = 1 << 16, n = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) { _pclose(p); return NULL; }
    size_t got;
    while ((got = fread(buf + n, 1, cap - n - 1, p)) > 0) {
        n += got;
        if (n + 1 >= cap) {
            cap *= 2;
            char *nb = (char *)realloc(buf, cap);
            if (!nb) break;
            buf = nb;
        }
    }
    _pclose(p);
    buf[n] = 0;
    return buf;
}

static int count_lines(const char *s) {
    int n = 0;
    for (; *s; s++) if (*s == '\n') n++;
    return n;
}

/* lines present now that were not present before */
static int new_lines(const char *before, const char *after) {
    char *copy = strdup(after ? after : "");
    int added = 0;
    char *save = NULL;
    for (char *line = strtok_r(copy, "\r\n", &save); line; line = strtok_r(NULL, "\r\n", &save)) {
        if (!before || !strstr(before, line)) added++;
    }
    free(copy);
    return added;
}

static int cmp_row(const void *a, const void *b) {
    const row_t *x = (const row_t *)a, *y = (const row_t *)b;
    int rx = strcmp(x->verdict, "OK") == 0 ? 2 : (strcmp(x->verdict, "RC1") == 0 ? 1 : 0);
    int ry = strcmp(y->verdict, "OK") == 0 ? 2 : (strcmp(y->verdict, "RC1") == 0 ? 1 : 0);
    if (rx != ry) return rx - ry;
    return strcmp(x->name, y->name);
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) g_repo = argv[++i];
        else if (!strcmp(argv[i], "--python") && i + 1 < argc) g_python = argv[++i];
        else if (!strcmp(argv[i], "--logs") && i + 1 < argc) g_logs = argv[++i];
        else if (!strcmp(argv[i], "--only") && i + 1 < argc) g_only = argv[++i];
        else if (!strcmp(argv[i], "--cap") && i + 1 < argc) g_cap = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--dry")) g_dry = 1;
        else {
            fprintf(stderr,
                    "usage: %s --python PY [--repo DIR] [--cap S] [--logs DIR] [--only PREFIX] [--dry]\n",
                    argv[0]);
            return 2;
        }
    }
    if (!g_python) {
        fprintf(stderr, "wc_audits: --python is required (the twin interpreter, not a tool)\n");
        return 2;
    }

    char wc[MAXPATH], logs[MAXPATH];
    path_join(wc, sizeof wc, g_repo, "tests/watercup");
    path_join(logs, sizeof logs, g_logs, "audit_fleet");
#ifdef _WIN32
    mkdir_p(logs);
#endif

    DIR *d = opendir(wc);
    if (!d) { fprintf(stderr, "cannot open %s\n", wc); return 2; }
    struct dirent *e;
    char *before = g_dry ? NULL : git_status(g_repo);
    printf("%-34s %4s %5s  %s\n", "script", "rc", "secs", "verdict");
    int ncrash = 0, ntimeout = 0, nok = 0, nother = 0;
    while ((e = readdir(d)) != NULL) {
        size_t l = strlen(e->d_name);
        if (l <= 3 || strcmp(e->d_name + l - 3, ".py") != 0) continue;
        if (!matches_prefix(e->d_name)) continue;
        if (strcmp(e->d_name, "watercup_twin_runtime.py") == 0) continue;

        char script[MAXPATH], logfile[MAXPATH];
        path_join(script, sizeof script, wc, e->d_name);
        snprintf(logfile, sizeof logfile, "%s/%s.log", logs, e->d_name);

        if (g_dry) {
            printf("\"%s\" \"%s\" > \"%s\"\n", g_python, script, logfile);
            continue;
        }

        time_t t0 = time(NULL);
        int timed_out = 0;
        int rc = -9;
#ifdef _WIN32
        rc = run_child(g_python, script, logfile, g_cap, &timed_out);
#endif
        int secs = (int)(time(NULL) - t0);

        row_t *r = &g_rows[g_nrows];
        snprintf(r->name, sizeof r->name, "%s", e->d_name);
        r->rc = rc;
        r->secs = secs;
        char *text = slurp(logfile, NULL);
        int has_tb = text && strstr(text, "Traceback (most recent call last)");
        free(text);
        if (timed_out) { snprintf(r->verdict, sizeof r->verdict, "TIMEOUT"); ntimeout++; }
        else if (has_tb) { snprintf(r->verdict, sizeof r->verdict, "CRASH"); ncrash++; }
        else if (rc != 0) { snprintf(r->verdict, sizeof r->verdict, "RC%d", rc); nother++; }
        else { snprintf(r->verdict, sizeof r->verdict, "OK"); nok++; }
        extract_detail(logfile, r->detail, sizeof r->detail);
        if (g_nrows < MAXROWS) g_nrows++;
        printf("%-34s %4d %5d  %s%s%s\n", r->name, rc, secs, r->verdict,
               r->detail[0] ? "  " : "", r->detail);
        fflush(stdout);
    }
    closedir(d);

    qsort(g_rows, (size_t)g_nrows, sizeof(row_t), cmp_row);
    if (ncrash || ntimeout) {
        printf("\ndead instruments:\n");
        for (int i = 0; i < g_nrows; i++)
            if (strcmp(g_rows[i].verdict, "OK") != 0)
                printf("  %-34s %-8s %s\n", g_rows[i].name, g_rows[i].verdict, g_rows[i].detail);
    }
    printf("\n%d script(s): %d OK, %d CRASH, %d TIMEOUT, %d other\n",
           g_nrows, nok, ncrash, ntimeout, nother);

    if (!g_dry) {
        char *after = git_status(g_repo);
        if (after) {
            int added = new_lines(before, after);
            printf("tree: %d tracked path(s) changed by this run%s\n", added,
                   added ? " -- REVIEW before committing" : "");
            free(after);
        }
        free(before);
    }

    return (ncrash || ntimeout) ? 1 : 0;
}
