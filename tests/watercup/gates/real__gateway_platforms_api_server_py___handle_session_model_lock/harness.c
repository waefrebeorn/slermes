/* gate: _handle_session_model_lock */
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
        WCUP_BEGIN("_handle_session_model_lock");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "get_err") && json_obj_get(fx, "get_err")->type == JSON_BOOL && json_obj_get(fx, "get_err")->bool_val) ? "GETERR" : ((json_obj_get(fx, "lock_err") && json_obj_get(fx, "lock_err")->type == JSON_BOOL && json_obj_get(fx, "lock_err")->bool_val) ? "LOCKERR" : ((json_obj_get(fx, "persist_ok") && json_obj_get(fx, "persist_ok")->type == JSON_BOOL && json_obj_get(fx, "persist_ok")->bool_val) ? "locked|ok" : "ERR500")));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_session_model_lock");
    }
    return 0;
}
