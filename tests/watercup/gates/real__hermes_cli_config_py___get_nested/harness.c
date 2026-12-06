/* gate: real__hermes_cli_config_py___get_nested
 *
 * Fixtures are "CFG_JSON|KEY" (key may contain dots/backslashes);
 * pack the JSON dump of the found value, or "missing" (_MISSING).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *config_py_get_nested(const json_t *config, const char *dotted_key);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _get_nested <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_nested");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *cfg_s = bar ? strndup(fix, (size_t)(bar - fix)) : NULL;
        char *err = NULL;
        json_t *cfg = cfg_s ? json_parse(cfg_s, &err) : NULL;
        json_t *res = (cfg && bar) ? config_py_get_nested(cfg, bar + 1) : NULL;
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "missing");
        free(dump);
        if (cfg) json_free(cfg);
        free(cfg_s); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_nested");
    }
    return 0;
}
