/* gate: real__hermes_cli_config_py__get_config_value
 *
 * Fixtures are "MODE|KEY|ENVVAL|CFG_JSON" (ENVVAL "-1" = missing env).
 * MODE: plain (redact on), raw, json (as_json), noact (redact off).
 * Pack: "<exit>:<formatted value>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern int config_get_config_value_core(const json_t *cfg, const char *key,
                                        const char *env_value, int env_routed,
                                        int redact_enabled, int as_json, int raw,
                                        char *out, size_t out_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_config_value <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_config_value");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        const char *b3 = b2 ? strchr(b2 + 1, '|') : NULL;
        char pack[16384];
        if (!b1 || !b2 || !b3) { snprintf(pack, sizeof(pack), "badfixture"); WCUP_VALSTR(pack); }
        else {
            char *mode = strndup(fix, (size_t)(b1 - fix));
            char *key = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            char *envval = strndup(b2 + 1, (size_t)(b3 - (b2 + 1)));
            char *err = NULL;
            json_t *cfg = json_parse(b3 + 1, &err);
            int raw = strcmp(mode, "raw") == 0;
            int as_json = strcmp(mode, "json") == 0;
            int redact = strcmp(mode, "noact") != 0;
            const char *ev = (strcmp(envval, "-1") == 0) ? NULL : envval;
            char *out = (char *)malloc(16384);
            int rc = config_get_config_value_core(cfg, key, ev, 0, redact, as_json, raw, out, 16384);
            snprintf(pack, sizeof(pack), "%d:%s", rc, out ? out : "");
            WCUP_VALSTR(pack);
            free(out);
            if (cfg) json_free(cfg);
            free(mode); free(key); free(envval); free(err);
        }
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_config_value");
    }
    return 0;
}
