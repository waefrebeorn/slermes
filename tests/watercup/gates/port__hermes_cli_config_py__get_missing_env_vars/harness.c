/* gate: port__hermes_cli_config_py__get_missing_env_vars
 * Fixtures "REQ|OPT|ONLY" (ONLY 0/1); WC_SET_VAR set in env both sides. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *cfg_get_missing_env_vars_core(const char *required_json, const char *optional_json, int required_only);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("WC_SET_VAR", "present", 1);
    unsetenv("WC_MISSING_VAR");
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_missing_env_vars");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[8192];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *req = strndup(fix, (size_t)(b1 - fix));
            char *opt = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            int only = (b2[1] == '1');
            char *res = cfg_get_missing_env_vars_core(req, opt, only);
            snprintf(pack, sizeof(pack), "%s", res ? res : "NULL");
            free(res); free(req); free(opt);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_missing_env_vars");
    }
    return 0;
}
