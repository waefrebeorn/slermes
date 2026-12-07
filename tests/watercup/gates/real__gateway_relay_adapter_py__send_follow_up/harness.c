/* gate: send_follow_up */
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
        WCUP_BEGIN("send_follow_up");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "has_transport") && json_obj_get(fx, "has_transport")->type == JSON_BOOL && json_obj_get(fx, "has_transport")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "False|no transport|none");
            else snprintf(pack, sizeof(pack), "True|m7|%s", (json_obj_get(fx, "fronts_prefix") && json_obj_get(fx, "fronts_prefix")->type == JSON_BOOL && json_obj_get(fx, "fronts_prefix")->bool_val ? 1 : 0) ? "discord" : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_follow_up");
    }
    return 0;
}
