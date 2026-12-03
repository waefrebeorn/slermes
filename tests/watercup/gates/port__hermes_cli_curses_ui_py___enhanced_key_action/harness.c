/* gate: port__hermes_cli_curses_ui_py___enhanced_key_action
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_enhanced_key_action" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\curses_ui.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * curses_ui_enhanced_key_action(int codepoint, int modifier);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _enhanced_key_action <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_enhanced_key_action");
        char *r = curses_ui_enhanced_key_action((int)strtol(argv[i], NULL, 10), (int)strtol(argv[2 + (idx + 1) % n], NULL, 10));
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_enhanced_key_action");
    }
    return 0;
}
