/* gate: real__agent_coding_context_py___has_code_files
 *
 * Was a GAP SENTINEL: it returned the literal "_has_code_files" for every input, so the gate read as a gap
 * whatever src/ held. The port is coding_ctx_has_code_files (src/agent/coding_context.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool coding_ctx_has_code_files(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_has_code_files");
        bool r = coding_ctx_has_code_files(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_has_code_files");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
