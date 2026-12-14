/* gate: real__tools_browser_use_cli_py___blocked_url_in_code
 *
 * Was a GAP SENTINEL: it returned the literal "_blocked_url_in_code" for every input, so the gate read as a gap
 * whatever src/ held. The port is bu_blocked_url_in_code (src/tools/browser_use_cli.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bu_blocked_url_in_code(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_blocked_url_in_code");
        char *r = bu_blocked_url_in_code(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_blocked_url_in_code");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
