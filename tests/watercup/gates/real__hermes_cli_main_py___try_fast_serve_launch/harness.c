/* gate: _try_fast_serve_launch */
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
        WCUP_BEGIN("_try_fast_serve_launch");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if ((json_obj_get(fx, "disable_env") && json_obj_get(fx, "disable_env")->type == JSON_BOOL && json_obj_get(fx, "disable_env")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "False|disable");
            else if (!(json_obj_get(fx, "is_serve") && json_obj_get(fx, "is_serve")->type == JSON_BOOL && json_obj_get(fx, "is_serve")->bool_val ? 1 : 0) || (json_obj_get(fx, "has_help") && json_obj_get(fx, "has_help")->type == JSON_BOOL && json_obj_get(fx, "has_help")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "False|argv");
            else snprintf(pack, sizeof(pack), "other");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_try_fast_serve_launch");
    }
    return 0;
}
