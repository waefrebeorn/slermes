/* gate: real__hermes_cli_config_py___unset_nested
 *
 * Fixtures are "CFG_JSON|KEY"; pack dump(mutated cfg) + "|" + removed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern int config_py_unset_nested(json_t *config, const char *dotted_key);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _unset_nested <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_unset_nested");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *cfg_s = bar ? strndup(fix, (size_t)(bar - fix)) : NULL;
        char *err = NULL;
        json_t *cfg = cfg_s ? json_parse(cfg_s, &err) : NULL;
        int removed = (cfg && bar) ? config_py_unset_nested(cfg, bar + 1) : 0;
        char *dump = cfg ? json_dumps_default(cfg) : NULL;
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s|%d", dump ? dump : "NULL", removed);
        WCUP_VALSTR(pack);
        free(dump);
        if (cfg) json_free(cfg);
        free(cfg_s); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_unset_nested");
    }
    return 0;
}
