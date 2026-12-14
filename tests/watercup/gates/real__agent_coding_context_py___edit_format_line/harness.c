/* gate: real__agent_coding_context_py___edit_format_line
 *
 * Was a GAP SENTINEL: it returned the literal "_edit_format_line" for every input, so the gate read as a gap
 * whatever src/ held. The port is coding_ctx_edit_format_line (src/agent/coding_context.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * coding_ctx_edit_format_line(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_edit_format_line");
        const char *r = coding_ctx_edit_format_line(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_edit_format_line");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
