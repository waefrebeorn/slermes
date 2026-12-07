/* gate: should_compress */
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
        WCUP_BEGIN("should_compress");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            int over = (json_obj_get(fx, "tokens") && json_obj_get(fx, "tokens")->type == JSON_NUMBER ? json_obj_get(fx, "tokens")->num_val : 0.0) >= (json_obj_get(fx, "threshold") && json_obj_get(fx, "threshold")->type == JSON_NUMBER ? json_obj_get(fx, "threshold")->num_val : 0.0);
            snprintf(pack, sizeof(pack), "%s", (over && !(json_obj_get(fx, "blocked") && json_obj_get(fx, "blocked")->type == JSON_BOOL && json_obj_get(fx, "blocked")->bool_val ? 1 : 0)) ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("should_compress");
    }
    return 0;
}
