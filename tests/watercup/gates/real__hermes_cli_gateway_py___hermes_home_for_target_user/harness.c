/* gate: _hermes_home_for_target_user */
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
        WCUP_BEGIN("_hermes_home_for_target_user");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *current = (json_obj_get(fx, "hermes_home") && json_obj_get(fx, "hermes_home")->type == JSON_STRING ? json_obj_get(fx, "hermes_home")->str_val : NULL);
            const char *target = (json_obj_get(fx, "target_home_dir") && json_obj_get(fx, "target_home_dir")->type == JSON_STRING ? json_obj_get(fx, "target_home_dir")->str_val : NULL);
            const char *deflt = "/home/cur/.hermes";
            size_t dl = strlen(deflt);
            const char *cur = current ? current : "";
            if (!strncmp(cur, deflt, dl) && (cur[dl] == '/' || cur[dl] == '\0'))
                snprintf(pack, sizeof(pack), "%s/.hermes%s", target ? target : "", cur + dl);
            else
                snprintf(pack, sizeof(pack), "%s", cur);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_hermes_home_for_target_user");
    }
    return 0;
}
