/* gate: port__hermes_cli_agent_import_py__load_yaml_file
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "load_yaml_file" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/agent_import.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * ai_load_yaml_from_string(const char *yaml_text);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s load_yaml_file <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("load_yaml_file");
        char *r = ai_load_yaml_from_string(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("load_yaml_file");
    }
    return 0;
}
