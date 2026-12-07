/* gate: select_provider_and_model */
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
#include <stdint.h>
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("select_provider_and_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "|  Current model:    %s|  Active provider:  %s||No change.", (json_obj_get(fx, "current_model") && json_obj_get(fx, "current_model")->type == JSON_STRING ? json_obj_get(fx, "current_model")->str_val : NULL) ? (json_obj_get(fx, "current_model") && json_obj_get(fx, "current_model")->type == JSON_STRING ? json_obj_get(fx, "current_model")->str_val : NULL) : "", (json_obj_get(fx, "active_label") && json_obj_get(fx, "active_label")->type == JSON_STRING ? json_obj_get(fx, "active_label")->str_val : NULL) ? (json_obj_get(fx, "active_label") && json_obj_get(fx, "active_label")->type == JSON_STRING ? json_obj_get(fx, "active_label")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("select_provider_and_model");
    }
    return 0;
}
