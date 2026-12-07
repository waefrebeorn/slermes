/* gate: _windows_console_window_attached */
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
        WCUP_BEGIN("_windows_console_window_attached");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            if (!(json_obj_get(fx, "is_windows") && json_obj_get(fx, "is_windows")->type == JSON_BOOL && json_obj_get(fx, "is_windows")->bool_val ? 1 : 0) || (json_obj_get(fx, "raise_attr") && json_obj_get(fx, "raise_attr")->type == JSON_BOOL && json_obj_get(fx, "raise_attr")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none");
            else snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "has_window") && json_obj_get(fx, "has_window")->type == JSON_BOOL && json_obj_get(fx, "has_window")->bool_val ? 1 : 0) ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_windows_console_window_attached");
    }
    return 0;
}
