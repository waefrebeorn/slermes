/* gate: real__tools_memory_tool_py___read_failed_error
 *
 * Was a GAP SENTINEL: it returned the literal "_read_failed_error" for every input, so the gate read as a gap
 * whatever src/ held. The port is memory_tool_read_failed_error (src/tools/memory_tool_pure.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * memory_tool_read_failed_error(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_failed_error");
        char *r = memory_tool_read_failed_error(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_failed_error");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
