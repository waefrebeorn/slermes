/* gate: _windows_scheduled_task_supervises */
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
        WCUP_BEGIN("_windows_scheduled_task_supervises");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *st = (json_obj_get(fx, "state") && json_obj_get(fx, "state")->type == JSON_STRING ? json_obj_get(fx, "state")->str_val : NULL);
            int sup = st && (!strcmp(st, "Ready") || !strcmp(st, "Running") || !strcmp(st, "Queued"));
            snprintf(pack, sizeof(pack), "%d|%s", sup, (json_obj_get(fx, "task_name") && json_obj_get(fx, "task_name")->type == JSON_STRING ? json_obj_get(fx, "task_name")->str_val : NULL) ? (json_obj_get(fx, "task_name") && json_obj_get(fx, "task_name")->type == JSON_STRING ? json_obj_get(fx, "task_name")->str_val : NULL) : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_windows_scheduled_task_supervises");
    }
    return 0;
}
