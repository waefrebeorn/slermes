/* gate: port__hermes_cli_doctor_py___doctor_tool_availability_detail
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_doctor_tool_availability_detail" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\doctor.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * doctor_tool_availability_detail(const char *toolset, const char *kanban_task_env);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _doctor_tool_availability_detail <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("_doctor_tool_availability_detail");
        char *r = doctor_tool_availability_detail(a0, a1);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_doctor_tool_availability_detail");
    }
    return 0;
}
