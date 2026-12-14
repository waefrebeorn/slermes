/* gate: real__gateway_slash_commands_py___resume_row_visible
 *
 * Was a GAP SENTINEL: it returned the literal "_resume_row_visible" for every input, so the gate read as a gap
 * whatever src/ held. The port is slash_resume_row_visible (src/gateway/slash_commands.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool slash_resume_row_visible(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resume_row_visible");
        bool r = slash_resume_row_visible(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resume_row_visible");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
