/* gate: real__hermes_cli_config_py__save_env_value_secure
 * Fixtures "KEY|VALUE|LIFECYCLE_OK". Pack result JSON or "raise". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *cfg_save_env_value_secure_core(const char *key, const char *value, int lifecycle_ok);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("save_env_value_secure");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[4096];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *key = strndup(fix, (size_t)(b1 - fix));
            char *val = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            int ok = (b2[1] == '1');
            char *res = cfg_save_env_value_secure_core(key, val, ok);
            snprintf(pack, sizeof(pack), "%s", res ? res : "raise");
            free(res); free(key); free(val);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("save_env_value_secure");
    }
    return 0;
}
