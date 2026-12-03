/* gate: port__hermes_cli_agent_import_py__default_source_dir
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "default_source_dir" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/agent_import.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * ai_default_source_dir(const char *agent, const char *home);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s default_source_dir <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("default_source_dir");
        char *r = ai_default_source_dir(a0, a1);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("default_source_dir");
    }
    return 0;
}
