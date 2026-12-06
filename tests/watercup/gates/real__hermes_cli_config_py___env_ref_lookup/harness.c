/* gate: real__hermes_cli_config_py___env_ref_lookup
 * Fixtures are var names; WC_LOOKUP_VAR set both sides. Pack value or "none". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern const char *config_py_env_ref_lookup(const char *name);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("WC_LOOKUP_VAR", "lookval", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_env_ref_lookup");
        const char *res = config_py_env_ref_lookup(argv[i]);
        WCUP_VALSTR(res ? res : "none");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_env_ref_lookup");
    }
    return 0;
}
