/* gate: _planned_restart_notification_path */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_planned_restart_path_core(const char *home, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_planned_restart_notification_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pp[1024];
        gw_planned_restart_path_core((json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL), pp, sizeof(pp));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", pp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_planned_restart_notification_path");
    }
    return 0;
}
