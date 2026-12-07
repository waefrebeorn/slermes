/* gate: _run_agent */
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
        WCUP_BEGIN("_run_agent");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s|%lld|%s", (json_obj_get(fx, "final_response") && json_obj_get(fx, "final_response")->type == JSON_STRING ? json_obj_get(fx, "final_response")->str_val : NULL) ? (json_obj_get(fx, "final_response") && json_obj_get(fx, "final_response")->type == JSON_STRING ? json_obj_get(fx, "final_response")->str_val : NULL) : "", (long long)(json_obj_get(fx, "usage_total") && json_obj_get(fx, "usage_total")->type == JSON_NUMBER ? json_obj_get(fx, "usage_total")->num_val : 0.0), (json_obj_get(fx, "calls_pack") && json_obj_get(fx, "calls_pack")->type == JSON_STRING ? json_obj_get(fx, "calls_pack")->str_val : NULL) ? (json_obj_get(fx, "calls_pack") && json_obj_get(fx, "calls_pack")->type == JSON_STRING ? json_obj_get(fx, "calls_pack")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_run_agent");
    }
    return 0;
}
