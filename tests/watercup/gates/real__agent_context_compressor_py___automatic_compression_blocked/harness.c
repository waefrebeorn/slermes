/* gate: _automatic_compression_blocked */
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
        WCUP_BEGIN("_automatic_compression_blocked");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int first = (json_obj_get(fx, "local_first") && json_obj_get(fx, "local_first")->type == JSON_BOOL && json_obj_get(fx, "local_first")->bool_val) ? 1 : 0;
            int second = (json_obj_get(fx, "local_second") && json_obj_get(fx, "local_second")->type == JSON_BOOL && json_obj_get(fx, "local_second")->bool_val) ? 1 : 0;
            if (!first) snprintf(pack, sizeof(pack), "False|0|1");
            else snprintf(pack, sizeof(pack), "%s|1|2", second ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_automatic_compression_blocked");
    }
    return 0;
}
