/* gate: port__hermes_cli_focus_view_py__focus_statusbar_segment
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "focus_statusbar_segment" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\focus_view.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * fv_focus_statusbar_segment(bool enabled);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s focus_statusbar_segment <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("focus_statusbar_segment");
        char *r = fv_focus_statusbar_segment((strtol(argv[i], NULL, 10) != 0));
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("focus_statusbar_segment");
    }
    return 0;
}
