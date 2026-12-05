
/* Water-cup harness: _has_upstream_remote.
 * The reference shells out to git, so the fixture NAMES a repo state and both sides BUILD it: a fresh
 * directory, `git init`, and an `upstream` remote only when the fixture asks for one. Nothing is copied
 * between the two sides -- they each construct the state independently, so a cup cannot agree by
 * accident.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>
#include "watercup.h"

extern bool uc_has_upstream_remote(const char *git_cmd[], const char *cwd);

static int b64d(const char *in, char *out, size_t cap) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0; int v = 0, bits = 0;
    for (const char *p = in; *p && o + 1 < cap; p++) {
        const char *q = strchr(T, *p);
        if (!q) break;
        v = (v << 6) | (int)(q - T); bits += 6;
        if (bits >= 8) { bits -= 8; out[o++] = (char)((v >> bits) & 0xFF); }
    }
    out[o] = '\0';
    return (int)o;
}

static unsigned long seq = 0;

/* system() needs a shell: cmd.exe via ComSpec/PATH. Under the gate runner that environment is
 * stripped, so `git init` failed while the same binary worked from an interactive shell -- and the
 * gate reported PORT BLIND for a port that was correct. _spawnv spawns argv directly, no shell. */
static int run_git(const char *exe, const char *const *argv) {
    return (int)_spawnv(_P_WAIT, exe, argv);
}

static const char *cwd_of_record(void) {
    static char buf[1024];
    if (_getcwd(buf, sizeof buf)) return buf;
    return "?";
}

/* `git` is not on the PATH of a bare native exe on this host, and the reference needs a REAL git for
 * the same reason. Resolve one binary for both sides instead of relying on the shell. */
static const char *git_exe(void) {
    static const char *cands[] = {
        "C:/Program Files/Git/cmd/git.exe", /* present on this box */
        "C:/Program Files/Git/cmd/git.exe",
        "C:/Users/eman5/AppData/Local/hermes/tools/git-2.53.0-win32-x64/mingw64/bin/git.exe",
        "git", NULL };
    for (int i = 0; cands[i]; i++) if (!strcmp(cands[i], "git") || _access(cands[i], 0) == 0) return cands[i];
    return "git";
}

static void build(const char *spec, char *dir, size_t cap) {
    snprintf(dir, cap, "wc_up_%lu", ++seq);
    _mkdir(dir);
    if (!strcmp(spec, "notrepo")) return;              /* a directory that is not a git repo */
    const char *init_argv[] = { git_exe(), "-C", dir, "init", "-q", NULL };
    if (run_git(git_exe(), init_argv) != 0) {   /* a fixture that cannot be built must NOT be scored as a false cup */
        fprintf(stderr, "HARNESS DEFECT: git init failed for %s (git_exe=%s) cwd=%s\n", dir, git_exe(), cwd_of_record());
        exit(3);
    }
    if (!strcmp(spec, "upstream")) {
        const char *add_argv[] = { git_exe(), "-C", dir, "remote", "add", "upstream",
                                   "https://example.invalid/up.git", NULL };
        if (run_git(git_exe(), add_argv) != 0) { fprintf(stderr, "HARNESS DEFECT: remote add failed for %s\n", dir); exit(3); }
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <raw> <b64>\n", argv[0]); return 2; }
    static char spec[256], dir[1024];
    const char *git_cmd[] = { git_exe(), NULL };
    for (int a = 2; a < argc; a++) {
        WCUP_BEGIN("uc_has_upstream_remote");
        b64d(argv[a], spec, sizeof spec);
        build(spec, dir, sizeof dir);
        /* CreateProcess needs a FULL lpCurrentDirectory; a relative one silently fails to spawn, which
         * reads exactly like "the port ignores its argument". */
        char absdir[2048];
        if (!_fullpath(absdir, dir, sizeof absdir)) snprintf(absdir, sizeof absdir, "%s", dir);
        bool got = uc_has_upstream_remote(git_cmd, absdir);
        char cupbuf[16];
        snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
        if (getenv("UP_DBG")) fprintf(stderr, "TXT[%s] spec=[%s] dir=[%s]\n", cupbuf, spec, dir);
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("uc_has_upstream_remote");
    }
    return 0;
}
