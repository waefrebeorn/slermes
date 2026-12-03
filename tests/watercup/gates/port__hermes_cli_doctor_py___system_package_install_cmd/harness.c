/* gate: port__hermes_cli_doctor_py___system_package_install_cmd
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_system_package_install_cmd" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\doctor_helpers.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * doctor_system_package_install_cmd(const char *package);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _system_package_install_cmd <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_system_package_install_cmd");
        char *r = doctor_system_package_install_cmd(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_system_package_install_cmd");
    }
    return 0;
}
