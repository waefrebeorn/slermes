/* gate: _guard_noninteractive_user_config */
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
        WCUP_BEGIN("_guard_noninteractive_user_config");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if ((json_obj_get(fx, "validated") && json_obj_get(fx, "validated")->type == JSON_BOOL && json_obj_get(fx, "validated")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "ok|validated");
            else if (!(json_obj_get(fx, "is_noninteractive") && json_obj_get(fx, "is_noninteractive")->type == JSON_BOOL && json_obj_get(fx, "is_noninteractive")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "ok|interactive");
            else if ((json_obj_get(fx, "config_ok") && json_obj_get(fx, "config_ok")->type == JSON_BOOL && json_obj_get(fx, "config_ok")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "ok|checked");
            else snprintf(pack, sizeof(pack), "exit:2");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_guard_noninteractive_user_config");
    }
    return 0;
}
