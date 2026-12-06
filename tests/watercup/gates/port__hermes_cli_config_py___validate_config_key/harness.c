/* gate: port__hermes_cli_config_py___validate_config_key
 *
 * Fixtures are "KEY|RUNTIME|DEFAULTS_JSON" (RUNTIME 0/1 = the
 * is_runtime_read_key verdict). Pack "<known>:<suggestion>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern int config_validate_config_key_core(const json_t *defaults, const char *key,
                                           int runtime_read, char *suggestion, size_t sugg_sz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _validate_config_key <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_validate_config_key");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[8192];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *key = strndup(fix, (size_t)(b1 - fix));
            int runtime_read = (b2 > b1 + 1 && b1[1] == '1');
            char *err = NULL;
            json_t *defs = json_parse(b2 + 1, &err);
            char sugg[1024];
            int known = config_validate_config_key_core(defs, key, runtime_read, sugg, sizeof(sugg));
            snprintf(pack, sizeof(pack), "%d:%s", known, sugg);
            free(key);
            if (defs) json_free(defs);
            free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_validate_config_key");
    }
    return 0;
}
