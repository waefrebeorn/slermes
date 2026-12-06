/* gate: real__hermes_cli_config_py___is_env_config_key -- pack 0/1 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern int config_py_is_env_config_key(const char *key);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_env_config_key");
        char pack[8];
        snprintf(pack, sizeof(pack), "%d", config_py_is_env_config_key(argv[i]) ? 1 : 0);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_env_config_key");
    }
    return 0;
}
