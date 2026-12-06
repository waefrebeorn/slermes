/* gate: real__hermes_cli_config_py___set_nested
 *
 * _set_nested(config, dotted_key, value) mutating gate. Fixtures are
 * "CFG_JSON|KEY|VALUE_JSON" (key may itself contain dots/backslashes;
 * value is the remainder after the second '|'). Pack: "ok<dump>" of the
 * mutated config, or "err" when the call fails (LIVE raise vs C -1 --
 * error KIND collapses, value-level behaviour is cupped).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern int config_py_set_nested(json_t *config, const char *dotted_key, json_t *value);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _set_nested <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_set_nested");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[8192];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); WCUP_VALSTR(pack); }
        else {
            char *cfg_s = strndup(fix, (size_t)(b1 - fix));
            char *key_s = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            char *err = NULL;
            json_t *cfg = json_parse(cfg_s, &err);
            json_t *val = json_parse(b2 + 1, &err);
            int rc = (cfg && val) ? config_py_set_nested(cfg, key_s, val) : -1;
            if (rc == 0 && cfg) {
                char *dump = json_dumps_default(cfg);
                snprintf(pack, sizeof(pack), "ok%s", dump ? dump : "");
                free(dump);
            } else {
                snprintf(pack, sizeof(pack), "err");
            }
            WCUP_VALSTR(pack);
            if (cfg) json_free(cfg);
            if (val) json_free(val);
            free(cfg_s); free(key_s); free(err);
        }
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_set_nested");
    }
    return 0;
}
