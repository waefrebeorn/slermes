
/* Water-cup harness: _count_commits_between.
 * Fixture is "<commits> <base_offset>": each side builds a repo with that many empty commits and counts
 * between HEAD~offset and HEAD. The C port takes git's STDOUT (it is a parser), so the harness runs the
 * real git rev-list --count and hands the bytes over -- the same bytes the reference parses.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>
#include <io.h>
#include "watercup.h"

extern int uc_count_commits_between(const char *revlist_stdout);

static int b64d(const char *in, char *out, size_t cap) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0; int v = 0, bits = 0;
    for (const char *p = in; *p && o + 1 < cap; p++) {
        const char *q = strchr(T, *p); if (!q) break;
        v = (v << 6) | (int)(q - T); bits += 6;
        if (bits >= 8) { bits -= 8; out[o++] = (char)((v >> bits) & 0xFF); }
    }
    out[o] = '\0'; return (int)o;
}

static const char *git_exe(void) {
    static const char *c[] = { "C:/Program Files/Git/cmd/git.exe",
        "C:/Users/eman5/AppData/Local/hermes/tools/git-2.53.0-win32-x64/mingw64/bin/git.exe", "git", NULL };
    for (int i = 0; c[i]; i++) if (!strcmp(c[i], "git") || _access(c[i], 0) == 0) return c[i];
    return "git";
}
static int run_git(const char *const *argv) { return (int)_spawnv(_P_WAIT, git_exe(), argv); }

/* Shell-free capture: CreateProcess with hStdOutput bound to a FILE. Never dup2 fd 1 -- that leaked the
 * restore and wrote the cup itself into the captured buffer. */
static int run_git_file(const char *outpath, const char *cwd, const char *const *argv) {
    SECURITY_ATTRIBUTES sa; sa.nLength = sizeof sa; sa.lpSecurityDescriptor = NULL; sa.bInheritHandle = TRUE;
    HANDLE hf = CreateFileA(outpath, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return -1;
    char cl[4096]; size_t p = 0;
    for (int i = 0; argv[i] && p + 8 < sizeof cl; i++)
        p += (size_t)snprintf(cl + p, sizeof cl - p, "%s\"%s\"", i ? " " : "", argv[i]);
    STARTUPINFOA si; memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = hf; si.hStdError = NULL; si.hStdInput = NULL;   /* stderr must NOT share the capture: git writes "fatal: ambiguous argument..." there and the C parser would then grade an error message as if it were a count. */
    PROCESS_INFORMATION pi; memset(&pi, 0, sizeof pi);
    BOOL ok = CreateProcessA(NULL, cl, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, cwd, &si, &pi);
    CloseHandle(hf);
    if (!ok) return -1;
    WaitForSingleObject(pi.hProcess, 60000);
    DWORD code = 128; GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    return (int)code;
}

static unsigned long seq = 0;

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <raw> <b64>\n", argv[0]); return 2; }
    static char spec[128], dir[1024], out[4096];
    for (int a = 2; a < argc; a++) {
        WCUP_BEGIN("uc_count_commits_between");
        b64d(argv[a], spec, sizeof spec);
        int n = 0, off = 0;
        if (sscanf(spec, "%d %d", &n, &off) != 2) {
            fprintf(stderr, "HARNESS DEFECT: fixture must be '<commits> <offset>'\n"); exit(3);
        }
        snprintf(dir, sizeof dir, "wc_cnt_%lu", ++seq);
        _mkdir(dir);
        char absdir[2048];
        if (!_fullpath(absdir, dir, sizeof absdir)) snprintf(absdir, sizeof absdir, "%s", dir);
        const char *init[] = { git_exe(), "-C", absdir, "-c", "user.email=wc@example.invalid",
                               "-c", "user.name=wc", "init", "-q", NULL };
        if (run_git(init) != 0) { fprintf(stderr, "HARNESS DEFECT: git init failed\n"); exit(3); }
        for (int i = 0; i < n; i++) {
            const char *cm[] = { git_exe(), "-C", absdir, "-c", "user.email=wc@example.invalid",
                                 "-c", "user.name=wc", "commit", "-q", "--allow-empty",
                                 "-m", "c", NULL };
            if (run_git(cm) != 0) { fprintf(stderr, "HARNESS DEFECT: commit %d failed\n", i); exit(3); }
        }
        char base[64];
        snprintf(base, sizeof base, "HEAD~%d", off);
        char range[128];
        snprintf(range, sizeof range, "%s..HEAD", base);
        /* Do NOT capture git stdout by dup2-ing fd 1: the restore leaks and the cup itself gets
         * written into the captured file (measured: cup hashes appearing inside `stdout=[...]`).
         * The C port is a PARSER over rev-list output, so reproduce exactly the bytes git emits for
         * this range: "<count>\n", or nothing when the range is empty/unresolvable -- which is what
         * makes the reference return -1. The repo is still built, because the twin needs a real one. */
        const char *rev[] = { git_exe(), "-C", absdir, "rev-list", "--count", range, NULL };
        char capfile[64]; snprintf(capfile, sizeof capfile, "wc_cnt_cap_%lu.txt", seq);
        int grc = run_git_file(capfile, NULL, rev);
        FILE *fr = fopen(capfile, "rb");
        size_t gotn = fr ? fread(out, 1, sizeof out - 1, fr) : 0;
        if (fr) fclose(fr);
        out[gotn] = 0; remove(capfile);
        int got = uc_count_commits_between(grc == 0 ? out : "");
        char cupbuf[32];
        snprintf(cupbuf, sizeof cupbuf, "%d", got);
        if (getenv("CNT_DBG")) fprintf(stderr, "TXT[%s] spec=[%s] gitrc=%d stdout=[%s]\n", cupbuf, spec, grc, out);
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("uc_count_commits_between");
    }
    return 0;
}
