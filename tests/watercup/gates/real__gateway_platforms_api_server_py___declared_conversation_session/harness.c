/* gate: _declared_conversation_session */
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
        WCUP_BEGIN("_declared_conversation_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", ((json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : NULL) && *(json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : NULL) && (json_obj_get(fx, "store_present") && json_obj_get(fx, "store_present")->type == JSON_BOOL && json_obj_get(fx, "store_present")->bool_val ? 1 : 0) && !(json_obj_get(fx, "beside_none") && json_obj_get(fx, "beside_none")->type == JSON_BOOL && json_obj_get(fx, "beside_none")->bool_val ? 1 : 0)) ? ((json_obj_get(fx, "found") && json_obj_get(fx, "found")->type == JSON_STRING ? json_obj_get(fx, "found")->str_val : NULL) ? (json_obj_get(fx, "found") && json_obj_get(fx, "found")->type == JSON_STRING ? json_obj_get(fx, "found")->str_val : NULL) : "none") : "none");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_declared_conversation_session");
    }
    return 0;
}
