/* gate: port__hermes_cli_curses_ui_py___read_numbered_input
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_read_numbered_input" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/curses_ui.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * curses_ui_read_numbered_input(const char *prompt_text);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _read_numbered_input <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_read_numbered_input");
        char *r = curses_ui_read_numbered_input(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_numbered_input");
    }
    return 0;
}
