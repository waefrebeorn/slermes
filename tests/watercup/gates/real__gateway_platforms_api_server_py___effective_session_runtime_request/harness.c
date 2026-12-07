/* gate: _effective_session_runtime_request */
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
        WCUP_BEGIN("_effective_session_runtime_request");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "requested_has") && json_obj_get(fx, "requested_has")->type == JSON_BOOL && json_obj_get(fx, "requested_has")->bool_val ? 1 : 0) ? "RUNTIME" : ((json_obj_get(fx, "persisted_tag") && json_obj_get(fx, "persisted_tag")->type == JSON_STRING ? json_obj_get(fx, "persisted_tag")->str_val : NULL) ? (json_obj_get(fx, "persisted_tag") && json_obj_get(fx, "persisted_tag")->type == JSON_STRING ? json_obj_get(fx, "persisted_tag")->str_val : NULL) : "RUNTIME"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_effective_session_runtime_request");
    }
    return 0;
}
