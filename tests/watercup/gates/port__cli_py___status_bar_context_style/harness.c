/* gate: port__cli_py___status_bar_context_style
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_status_bar_context_style" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\cli\cli_helpers2.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * cli_status_bar_context_style(int percent_used);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _status_bar_context_style <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_status_bar_context_style");
        char *r = cli_status_bar_context_style((int)strtol(argv[i], NULL, 10));
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_status_bar_context_style");
    }
    return 0;
}
