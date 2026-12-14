/* gate: real__tools_tool_backend_helpers_py___scoped_credential
 *
 * Was a GAP SENTINEL: it returned the literal "_scoped_credential" for every input, so the gate read as a gap
 * whatever src/ held. The port is tools_tool_backend_helpers__scoped_credential (src/tools/tool_backend_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * tools_tool_backend_helpers__scoped_credential(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_scoped_credential");
        char *r = tools_tool_backend_helpers__scoped_credential(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_scoped_credential");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
