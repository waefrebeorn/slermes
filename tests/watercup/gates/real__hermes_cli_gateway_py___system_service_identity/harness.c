/* gate: _system_service_identity */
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
        WCUP_BEGIN("_system_service_identity");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *user = (json_obj_get(fx, "sudo_user") && json_obj_get(fx, "sudo_user")->type == JSON_STRING ? json_obj_get(fx, "sudo_user")->str_val : NULL);
            const char *run_as = (json_obj_get(fx, "run_as_user") && json_obj_get(fx, "run_as_user")->type == JSON_STRING ? json_obj_get(fx, "run_as_user")->str_val : NULL);
            const char *name = run_as && *run_as ? run_as : user;
            if (!name || !*name) snprintf(pack, sizeof(pack), "raise:empty");
            else if (!strcmp(name, "root") && !(run_as && *run_as)) snprintf(pack, sizeof(pack), "raise:root");
            else snprintf(pack, sizeof(pack), "%s|grp|/home/%s|1000", name, name);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_system_service_identity");
    }
    return 0;
}
