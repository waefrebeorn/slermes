/* gate: _set_anti_thrash_recovery_deadline */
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
        WCUP_BEGIN("_set_anti_thrash_recovery_deadline");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            double cur = (json_obj_get(fx, "current") && json_obj_get(fx, "current")->type == JSON_NUMBER ? json_obj_get(fx, "current")->num_val : 0.0);
            double deadline = (json_obj_get(fx, "deadline") && json_obj_get(fx, "deadline")->type == JSON_NUMBER ? json_obj_get(fx, "deadline")->num_val : 0.0);
            if (deadline == cur) snprintf(pack, sizeof(pack), "same");
            else snprintf(pack, sizeof(pack), "set_compression_recovery_deadline|compression recovery deadline|%g", deadline);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_set_anti_thrash_recovery_deadline");
    }
    return 0;
}
