/* gate: port__hermes_cli_config_py___normalize_max_turns_config
 *
 * Fixtures are single CFG_JSON values. Pack: dump(result) or "err"
 * (NULL return <=> LIVE raise; error kind not cupped).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *config_py_normalize_max_turns(const json_t *config_in);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _normalize_max_turns_config <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_max_turns_config");
        char *err = NULL;
        json_t *cfg = json_parse(argv[i], &err);
        json_t *res = cfg ? config_py_normalize_max_turns(cfg) : NULL;
        char pack[8192];
        if (res) {
            char *dump = json_dumps_default(res);
            snprintf(pack, sizeof(pack), "%s", dump ? dump : "");
            free(dump);
        } else {
            snprintf(pack, sizeof(pack), "err");
        }
        WCUP_VALSTR(pack);
        if (res) json_free(res);
        if (cfg) json_free(cfg);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_max_turns_config");
    }
    return 0;
}
