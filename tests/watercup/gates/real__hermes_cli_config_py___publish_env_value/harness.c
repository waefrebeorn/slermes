/* gate: real__hermes_cli_config_py___publish_env_value
 * Fixtures "KEY|VALUE|SCOPE|ROUTED|LAUNCH" ("-" = NULL value/scope).
 * Pack "<scope dump>|<environ value or <unset>>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void cfg_publish_env_value_core(const char *key, const char *value, json_t *scope_obj, int routed, int launch_only);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_publish_env_value");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        const char *b3 = b2 ? strchr(b2 + 1, '|') : NULL;
        const char *b4 = b3 ? strchr(b3 + 1, '|') : NULL;
        char pack[8192];
        if (!b1 || !b2 || !b3 || !b4) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *key = strndup(fix, (size_t)(b1 - fix));
            char *val = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            char *scope_s = strndup(b2 + 1, (size_t)(b3 - (b2 + 1)));
            char *err = NULL;
            json_t *scope = strcmp(scope_s, "-") == 0 ? NULL : json_parse(scope_s, &err);
            setenv(key, "pre", 1);
            const char *vp = strcmp(val, "-") == 0 ? NULL : val;
            cfg_publish_env_value_core(key, vp, scope, b3[1] == '1', b4[1] == '1');
            const char *after = getenv(key);
            char *sdump = scope ? json_dumps_default(scope) : NULL;
            snprintf(pack, sizeof(pack), "%s|%s", sdump ? sdump : "none", after ? after : "<unset>");
            free(sdump);
            if (scope) json_free(scope);
            free(key); free(val); free(scope_s); free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_publish_env_value");
    }
    return 0;
}
