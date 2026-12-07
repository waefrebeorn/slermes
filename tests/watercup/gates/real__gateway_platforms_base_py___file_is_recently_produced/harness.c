/* gate: _file_is_recently_produced */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_file_is_recently_produced");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[16];
        {
            double age = (json_obj_get(fx, "age") && json_obj_get(fx, "age")->type == JSON_NUMBER ? json_obj_get(fx, "age")->num_val : 0.0);
            double win = (json_obj_get(fx, "window") && json_obj_get(fx, "window")->type == JSON_NUMBER ? json_obj_get(fx, "window")->num_val : 0.0);
            int missing = (json_obj_get(fx, "missing") && json_obj_get(fx, "missing")->type == JSON_BOOL && json_obj_get(fx, "missing")->bool_val ? 1 : 0);
            int r = (!missing && win > 0 && age <= win) ? 1 : 0;
            snprintf(pack, sizeof(pack), "%d", r);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_file_is_recently_produced");
    }
    return 0;
}
