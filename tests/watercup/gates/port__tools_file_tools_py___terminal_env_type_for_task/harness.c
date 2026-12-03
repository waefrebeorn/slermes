/* gate: port__tools_file_tools_py___terminal_env_type_for_task
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_terminal_env_type_for_task" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\tools\file_tools_helpers.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * file_tools_terminal_env_type_for_task(const char *task_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _terminal_env_type_for_task <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_terminal_env_type_for_task");
        char *r = file_tools_terminal_env_type_for_task(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_terminal_env_type_for_task");
    }
    return 0;
}
