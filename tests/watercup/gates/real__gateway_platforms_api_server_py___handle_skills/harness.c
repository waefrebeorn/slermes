/* gate: _handle_skills */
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
        WCUP_BEGIN("_handle_skills");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0) ? "ERR500" : ((json_obj_get(fx, "pack_names") && json_obj_get(fx, "pack_names")->type == JSON_STRING ? json_obj_get(fx, "pack_names")->str_val : NULL) ? (json_obj_get(fx, "pack_names") && json_obj_get(fx, "pack_names")->type == JSON_STRING ? json_obj_get(fx, "pack_names")->str_val : NULL) : ""));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_skills");
    }
    return 0;
}
