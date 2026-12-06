/* gate: real__hermes_cli_config_py___strip_default_values
 * Fixtures "CFG|DEFS|PRESERVE_JSON_ARRAYS". Pack dump(result). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *config_py_strip_default_values(const json_t *config, const json_t *defaults, const json_t *preserve);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_default_values");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char *err = NULL;
        json_t *cfg = NULL, *defs = NULL, *pres = NULL, *res = NULL;
        if (b1 && b2) {
            char *cs = strndup(fix, (size_t)(b1 - fix));
            char *ds = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            cfg = json_parse(cs, &err);
            defs = json_parse(ds, &err);
            pres = json_parse(b2 + 1, &err);
            free(cs); free(ds);
        }
        if (cfg && defs && pres) res = config_py_strip_default_values(cfg, defs, pres);
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        if (cfg) json_free(cfg);
        if (defs) json_free(defs);
        if (pres) json_free(pres);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_default_values");
    }
    return 0;
}
