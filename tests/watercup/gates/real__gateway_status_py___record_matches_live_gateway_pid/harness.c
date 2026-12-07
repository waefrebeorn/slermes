/* gate: _record_matches_live_gateway_pid */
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
        WCUP_BEGIN("_record_matches_live_gateway_pid");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *live = (json_obj_get(fx, "live_cmdline") && json_obj_get(fx, "live_cmdline")->type == JSON_STRING ? json_obj_get(fx, "live_cmdline")->str_val : NULL);
            int out;
            if (!live || !*live) out = (json_obj_get(fx, "record_looks") && json_obj_get(fx, "record_looks")->type == JSON_BOOL && json_obj_get(fx, "record_looks")->bool_val ? 1 : 0);
            else if (!(strstr(live, "gateway run") || strstr(live, "gateway restart"))) out = 0;
            else if ((json_obj_get(fx, "has_expected_home") && json_obj_get(fx, "has_expected_home")->type == JSON_BOOL && json_obj_get(fx, "has_expected_home")->bool_val ? 1 : 0) && (json_obj_get(fx, "host_serves") && json_obj_get(fx, "host_serves")->type == JSON_BOOL && json_obj_get(fx, "host_serves")->bool_val ? 1 : 0)) out = 1;
            else if (!(json_obj_get(fx, "has_expected_home") && json_obj_get(fx, "has_expected_home")->type == JSON_BOOL && json_obj_get(fx, "has_expected_home")->bool_val ? 1 : 0)) out = 1;
            else out = (json_obj_get(fx, "belongs") && json_obj_get(fx, "belongs")->type == JSON_BOOL && json_obj_get(fx, "belongs")->bool_val ? 1 : 0);
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_matches_live_gateway_pid");
    }
    return 0;
}
