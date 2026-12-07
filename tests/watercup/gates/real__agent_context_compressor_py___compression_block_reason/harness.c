/* gate: _compression_block_reason */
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
        WCUP_BEGIN("_compression_block_reason");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            double cd_until = (json_obj_get(fx, "ignore_cooldown") && json_obj_get(fx, "ignore_cooldown")->type == JSON_BOOL && json_obj_get(fx, "ignore_cooldown")->bool_val ? 1 : 0) ? 0.0 : (double)(json_obj_get(fx, "cooldown_until") && json_obj_get(fx, "cooldown_until")->type == JSON_NUMBER ? json_obj_get(fx, "cooldown_until")->num_val : 0.0);
            double sb_until = (double)(json_obj_get(fx, "backoff_until") && json_obj_get(fx, "backoff_until")->type == JSON_NUMBER ? json_obj_get(fx, "backoff_until")->num_val : 0.0);
            double now = (double)(json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0);
            if (cd_until - now > 0) snprintf(pack, sizeof(pack), "cooldown:%.0f", cd_until - now);
            else if (sb_until - now > 0) snprintf(pack, sizeof(pack), "structural_backoff:%.0f", sb_until - now);
            else snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "tripped") && json_obj_get(fx, "tripped")->type == JSON_BOOL && json_obj_get(fx, "tripped")->bool_val ? 1 : 0) ? "ineffective" : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_compression_block_reason");
    }
    return 0;
}
