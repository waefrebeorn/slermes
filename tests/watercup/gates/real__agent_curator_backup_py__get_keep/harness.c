/* gate: get_keep
 * Wired harness: calls cub_get_keep (curator_backup_ports.c)
 * with the fixture config section (absent -> {}). The previous
 * harness echoed the fixture expected field. A present non-
 * object cfg renders exc:AttributeError, mirroring Python's
 * uncaught .get failure (the twin stubs _load_config likewise).
 * The config-file reading arm is not exercised here.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern int cub_get_keep(const json_t *cfg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_keep");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *cfg = fx ? json_obj_get(fx, "cfg") : NULL;
        bool has_cfg_key = false;
        if (fx && fx->type == JSON_OBJECT) {
            for (size_t k = 0; k < fx->c.count; k++)
                if (strcmp(fx->c.keys[k], "cfg") == 0) has_cfg_key = true;
        }
        char pack[64];
        if (has_cfg_key && (!cfg || cfg->type != JSON_OBJECT)) {
            snprintf(pack, sizeof(pack), "exc:AttributeError");
        } else {
            snprintf(pack, sizeof(pack), "%d", cub_get_keep(cfg));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_keep");
    }
    return 0;
}
