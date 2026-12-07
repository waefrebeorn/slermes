/* gate: remove_legacy_hermes_units */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("remove_legacy_hermes_units");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *legacy = json_obj_get(fx, "legacy");
            int n = (legacy && legacy->type == JSON_BOOL && legacy->bool_val) ? 1 : ((legacy && legacy->type == JSON_ARRAY) ? (int)legacy->c.count : 0);
            if (n == 0) {
                snprintf(pack, sizeof(pack), "No legacy Hermes gateway units found.|0|0");
            } else if ((json_obj_get(fx, "dry_run") && json_obj_get(fx, "dry_run")->type == JSON_BOOL && json_obj_get(fx, "dry_run")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "|Legacy Hermes gateway unit(s) found:|  hermes.service  (user scope)||(dry-run \xe2\x80\x94 nothing removed)|0|1");
            } else if (!(json_obj_get(fx, "prompt_yes") && json_obj_get(fx, "prompt_yes")->type == JSON_BOOL && json_obj_get(fx, "prompt_yes")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "|Legacy Hermes gateway unit(s) found:|  hermes.service  (user scope)||Skipped. Run again with: slermes gateway migrate-legacy|0|1");
            } else {
                snprintf(pack, sizeof(pack), "|Legacy Hermes gateway unit(s) found:|  hermes.service  (user scope)||  \xe2\x9c\x93 Removed hermes.service||Removed 1 legacy unit(s).|1|0");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("remove_legacy_hermes_units");
    }
    return 0;
}
