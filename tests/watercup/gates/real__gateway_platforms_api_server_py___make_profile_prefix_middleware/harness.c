/* gate: _make_profile_prefix_middleware */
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
        WCUP_BEGIN("_make_profile_prefix_middleware");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int rejected = (json_obj_get(fx, "rejected") && json_obj_get(fx, "rejected")->type == JSON_BOOL && json_obj_get(fx, "rejected")->bool_val) ? 1 : 0;
            const char *prof = (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING) ? json_obj_get(fx, "profile")->str_val : "none";
            if (rejected) snprintf(pack, sizeof(pack), "REJECTED");
            else snprintf(pack, sizeof(pack), "ran|%s", prof);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_make_profile_prefix_middleware");
    }
    return 0;
}
