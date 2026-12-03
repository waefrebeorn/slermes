/* gate: port__hermes_cli_focus_view_py__effective_tool_progress_mode
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "effective_tool_progress_mode" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\focus_view.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * fv_effective_tool_progress_mode(bool focus_enabled,
                                             const char *configured_mode_str,
                                             bool mode_is_bool,
                                             bool mode_bool_val);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s effective_tool_progress_mode <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("effective_tool_progress_mode");
        char *r = fv_effective_tool_progress_mode((strtol(argv[i], NULL, 10) != 0), a1, (strtol(argv[2 + (idx + 2) % n], NULL, 10) != 0), (strtol(argv[2 + (idx + 3) % n], NULL, 10) != 0));
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("effective_tool_progress_mode");
    }
    return 0;
}
