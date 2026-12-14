/* gate: real__hermes_cli_approvals_suggest_py___unsafe_root_binary
 *
 * Was a GAP SENTINEL: it returned the literal "_unsafe_root_binary" for every input, so the gate read as a gap
 * whatever src/ held. The port is is_unsafe_root_binary (src/tools/approval.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool is_unsafe_root_binary(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_unsafe_root_binary");
        bool r = is_unsafe_root_binary(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_unsafe_root_binary");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
