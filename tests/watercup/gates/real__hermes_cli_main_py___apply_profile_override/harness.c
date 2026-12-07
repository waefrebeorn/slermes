/* gate: _apply_profile_override */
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
        WCUP_BEGIN("_apply_profile_override");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *prof = (json_obj_get(fx, "profile_name") && json_obj_get(fx, "profile_name")->type == JSON_STRING ? json_obj_get(fx, "profile_name")->str_val : NULL);
            const char *env_home = (json_obj_get(fx, "hermes_home_env") && json_obj_get(fx, "hermes_home_env")->type == JSON_STRING ? json_obj_get(fx, "hermes_home_env")->str_val : NULL);
            const char *root = (json_obj_get(fx, "root") && json_obj_get(fx, "root")->type == JSON_STRING ? json_obj_get(fx, "root")->str_val : NULL);
            if (prof && *prof) snprintf(pack, sizeof(pack), "%s/profiles/%s|%s", root ? root : "", prof, prof);
            else snprintf(pack, sizeof(pack), "%s|none", env_home ? env_home : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_profile_override");
    }
    return 0;
}
