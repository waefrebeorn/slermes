/* gate: real__hermes_cli_browser_connect_py__hint
 *
 * Was a GAP SENTINEL: it returned the literal "hint" for every input, so the gate read as a gap
 * whatever src/ held. The port is hcli_browser_hint (src/hermes_cli/util_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * hcli_browser_hint(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hint");
        char *r = hcli_browser_hint(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("hint");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
