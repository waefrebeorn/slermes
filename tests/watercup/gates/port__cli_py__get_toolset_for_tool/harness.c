/* gate: port__cli_py__get_toolset_for_tool
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "get_toolset_for_tool" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\cli.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * cli_get_toolset_for_tool(const char *tool_name);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_toolset_for_tool <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("get_toolset_for_tool");
        char *r = cli_get_toolset_for_tool(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_toolset_for_tool");
    }
    return 0;
}
