/* gate: real__hermes_cli_config_py__unset_config_value
 * Fixtures "KEY|CFG|MANAGED|KEYMANAGED|ENVKIND|ENVFOUND|TERMENV".
 * Pack "<exit>|<cfg dump>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int config_unset_config_value_core(const char *key, json_t *user_config,
                                          int managed, int key_managed,
                                          int env_kind, int env_found,
                                          int terminal_env_removed);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("unset_config_value");
        const char *fix = argv[i];
        const char *b[6];
        int nb = 0;
        for (const char *p = fix; *p && nb < 6; p++) if (*p == '|') b[nb++] = p;
        char pack[8192];
        if (nb < 6) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *key = strndup(fix, (size_t)(b[0] - fix));
            char *err = NULL;
            json_t *cfg = json_parse(strndup(b[0] + 1, (size_t)(b[1] - (b[0] + 1))), &err);
            int rc = config_unset_config_value_core(key, cfg,
                        b[1][1] == '1', b[2][1] == '1', b[3][1] - '0', b[4][1] == '1', b[5][1] == '1');
            char *dump = cfg ? json_dumps_default(cfg) : NULL;
            snprintf(pack, sizeof(pack), "%d|%s", rc, dump ? dump : "null");
            free(dump);
            if (cfg) json_free(cfg);
            free(key); free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("unset_config_value");
    }
    return 0;
}
