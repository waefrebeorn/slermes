/* gate: port__tools_computer_use_tool_py___cua_permission_mode
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_cua_permission_mode" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\tools\computer_use\computer_use_tool_ports.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * cut_cua_permission_mode(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _cua_permission_mode <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_cua_permission_mode");
        char *r = cut_cua_permission_mode(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cua_permission_mode");
    }
    return 0;
}
