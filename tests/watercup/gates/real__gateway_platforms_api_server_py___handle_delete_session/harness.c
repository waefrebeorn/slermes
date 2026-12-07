/* gate: _handle_delete_session */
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
        WCUP_BEGIN("_handle_delete_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "get_err") && json_obj_get(fx, "get_err")->type == JSON_BOOL && json_obj_get(fx, "get_err")->bool_val ? 1 : 0) ? "ERR" : ((json_obj_get(fx, "store_none") && json_obj_get(fx, "store_none")->type == JSON_BOOL && json_obj_get(fx, "store_none")->bool_val ? 1 : 0) ? "UNAVAIL" : ((json_obj_get(fx, "deleted") && json_obj_get(fx, "deleted")->type == JSON_BOOL && json_obj_get(fx, "deleted")->bool_val ? 1 : 0) ? "deleted" : "notfound")));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_delete_session");
    }
    return 0;
}
