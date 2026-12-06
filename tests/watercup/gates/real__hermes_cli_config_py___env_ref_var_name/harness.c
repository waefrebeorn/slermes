/* gate: real__hermes_cli_config_py___env_ref_var_name -- pack name or "none" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *config_py_env_ref_var_name(const char *ref);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_env_ref_var_name");
        char *res = config_py_env_ref_var_name(argv[i]);
        WCUP_VALSTR(res ? res : "none");
        free(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_env_ref_var_name");
    }
    return 0;
}
