/* gate: _slack_ignored_channels_from_gateway_config */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_slack_ignored_set_core(const json_t *raw);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_slack_ignored_channels_from_gateway_config");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *eff_raw = json_obj_get(fx, "raw");
        if (!json_obj_get(fx, "via_adapter") || (json_obj_get(fx, "via_adapter")->type == JSON_BOOL && !json_obj_get(fx, "via_adapter")->bool_val)) {
            if (!json_obj_get(fx, "via_config") || (json_obj_get(fx, "via_config")->type == JSON_BOOL && !json_obj_get(fx, "via_config")->bool_val)) {
                eff_raw = json_obj_get(fx, "env_raw");
            }
        }
        char *rr = gw_slack_ignored_set_core(eff_raw);
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_slack_ignored_channels_from_gateway_config");
    }
    return 0;
}
