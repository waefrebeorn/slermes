/* gate: real__tools_web_tools_py___get_capability_backend
 *
 * Was a GAP SENTINEL: it returned the literal "_get_capability_backend" for every input, so the gate read as a gap
 * whatever src/ held. The port is web_get_capability_backend (src/tools/web_tools.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * web_get_capability_backend(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_capability_backend");
        char *r = web_get_capability_backend(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_get_capability_backend");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
