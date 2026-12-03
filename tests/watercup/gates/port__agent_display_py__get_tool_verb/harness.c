/* gate: port__agent_display_py__get_tool_verb
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "get_tool_verb" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/display_tool_preview.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * cli_agent_display__get_tool_verb(const char *tool_name);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_tool_verb <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("get_tool_verb");
        char *r = cli_agent_display__get_tool_verb(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_tool_verb");
    }
    return 0;
}
