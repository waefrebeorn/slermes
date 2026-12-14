/* gate: real__tools_web_tools_py___is_backend_available
 *
 * Was a GAP SENTINEL: it returned the literal "_is_backend_available" for every input, so the gate read as a gap
 * whatever src/ held. The port is web_is_backend_available (src/tools/web_tools.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool web_is_backend_available(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_backend_available");
        bool r = web_is_backend_available(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_is_backend_available");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
