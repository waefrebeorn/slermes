/* gate: real__hermes_cli_config_py___env_var_policy_name
 * Fixtures "KEY|win|posix|default". Pack the policy name. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *config_py_env_var_policy_name_alloc(const char *key, int is_windows);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_env_var_policy_name");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *key = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        const char *mode = bar ? bar + 1 : "default";
        int win = strcmp(mode, "win") == 0 ? 1 : (strcmp(mode, "posix") == 0 ? 0 : -1);
        char *res = config_py_env_var_policy_name_alloc(key, win);
        WCUP_VALSTR(res ? res : "");
        free(res); free(key);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_env_var_policy_name");
    }
    return 0;
}
