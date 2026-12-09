/* gate: port__hermes_cli_banner_py___compute_git_banner_state
 * Wired harness (was a traced copy rendering "void").
 * Temp HERMES_HOME with no hermes-agent checkout; the port
 * signature takes no repo_dir, so both sides resolve their
 * own running-code checkout (quarry vs slermes build dir).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"


extern void banner_compute_git_banner_state(char *out_json, size_t out_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s banner_compute_git_banner_state <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("banner_compute_git_banner_state");
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_banner_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    setenv("SLERMES_HOME", home, 1);
    setenv("HERMES_HOME", home, 1);
    unsetenv("HERMES_BUILD_SHA");
    char out[4096];
    out[0] = '\0';
    banner_compute_git_banner_state(out, sizeof(out));
    WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("banner_compute_git_banner_state");
    }
    return 0;
}
