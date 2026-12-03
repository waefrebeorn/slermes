/* gate: port__agent_display_py__redact_browser_typed_text_for_display
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "redact_browser_typed_text_for_display" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/display_tool_preview.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * cli_agent_display__redact_browser_typed_text_for_display(const char *value_json, const char *typed_text);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s redact_browser_typed_text_for_display <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("redact_browser_typed_text_for_display");
        char *r = cli_agent_display__redact_browser_typed_text_for_display(argv[i], row1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("redact_browser_typed_text_for_display");
    }
    return 0;
}
