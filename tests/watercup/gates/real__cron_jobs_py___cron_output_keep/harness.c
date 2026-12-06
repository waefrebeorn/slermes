/* gate: _cron_output_keep core -- fixtures CFG_JSON */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cron_output_keep_core(const json_t *cfg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cron_output_keep");
        char *err = NULL;
        json_t *cfg = json_parse(argv[i], &err);
        int r = cron_output_keep_core(cfg);
        char pack[32];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (cfg) json_free(cfg);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cron_output_keep");
    }
    return 0;
}
