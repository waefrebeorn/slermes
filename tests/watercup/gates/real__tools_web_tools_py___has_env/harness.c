/* gate: real__tools_web_tools_py___has_env
 *
 * Was a GAP SENTINEL: it returned the literal "_has_env" for every input, so the gate read as a gap
 * whatever src/ held. The port is web_has_env (src/tools/web_tools.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool web_has_env(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_has_env");
        bool r = web_has_env(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_has_env");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
