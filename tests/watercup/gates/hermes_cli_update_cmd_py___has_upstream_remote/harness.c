
/* Water-cup harness: _has_upstream_remote.
 * The reference shells out to git, so the fixture NAMES a repo state and both sides BUILD it: a fresh
 * directory, `git init`, and an `upstream` remote only when the fixture asks for one. Nothing is copied
 * between the two sides -- they each construct the state independently, so a cup cannot agree by
 * accident.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

/* `git` is not on the PATH of a bare native exe on this host, and the reference needs a REAL git for
 * the same reason. Resolve one binary for both sides instead of relying on the shell. */
static const char *git_exe(void) {
    static const char *cands[] = {
        "C:/msys64/usr/bin/git.exe",       /* the git this box actually has */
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
    char cmd[1024];
    snprintf(cmd, sizeof cmd, "\"%s\" -C %s init -q", git_exe(), dir);
    if (system(cmd) != 0) { /* recorded as a build failure, not a cup */ fprintf(stderr, "HARNESS: init failed\n"); }
    if (!strcmp(spec, "upstream")) {
        snprintf(cmd, sizeof cmd, "\"%s\" -C %s remote add upstream https://example.invalid/up.git", git_exe(), dir);
        if (system(cmd) != 0) fprintf(stderr, "HARNESS: remote add failed\n");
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
        bool got = uc_has_upstream_remote(git_cmd, dir);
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
