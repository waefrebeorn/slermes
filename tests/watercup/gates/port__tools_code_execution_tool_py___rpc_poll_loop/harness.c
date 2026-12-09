/* gate: port__tools_code_execution_tool_py___rpc_poll_loop — traced copy of code_exec_rpc_poll_loop (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"


extern void code_exec_rpc_poll_loop(const char *rpc_dir);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s code_exec_rpc_poll_loop <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("code_exec_rpc_poll_loop");
    /* Port signature: single local dir scan, no stop seam.
     * Fixture kind exists -> scan an empty temp dir;
     * missing -> nonexistent path. Renders "returned". */
    const char *dir = "/nonexistent-wc-rpc-dir";
    if (argv[i] && strstr(argv[i], "exists")) {
        char tpath[1024];
        const char *td = getenv("TMPDIR");
        if (!td || !td[0]) {
            DWORD tl = GetTempPathA(sizeof(tpath), tpath);
            td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
            if (tl >= sizeof(tpath)) td = ".";
        }
        static char dirbuf[1100];
        snprintf(dirbuf, sizeof(dirbuf), "%swc_rpc_empty", td);
        mkdir(dirbuf);
        dir = dirbuf;
    }
    code_exec_rpc_poll_loop(dir);
    WCUP_VALSTR("returned");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("code_exec_rpc_poll_loop");
    }
    return 0;
}
