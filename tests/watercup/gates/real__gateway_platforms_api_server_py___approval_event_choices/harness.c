/* gate: _approval_event_choices */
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
        WCUP_BEGIN("_approval_event_choices");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "smart_denied") && json_obj_get(fx, "smart_denied")->type == JSON_BOOL && json_obj_get(fx, "smart_denied")->bool_val ? 1 : 0) || !(json_obj_get(fx, "allow_session") && json_obj_get(fx, "allow_session")->type == JSON_BOOL && json_obj_get(fx, "allow_session")->bool_val ? 1 : 0) ? "once,deny" : ((json_obj_get(fx, "allow_permanent") && json_obj_get(fx, "allow_permanent")->type == JSON_BOOL && json_obj_get(fx, "allow_permanent")->bool_val ? 1 : 0) ? "once,session,always,deny" : "once,session,deny"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_approval_event_choices");
    }
    return 0;
}
