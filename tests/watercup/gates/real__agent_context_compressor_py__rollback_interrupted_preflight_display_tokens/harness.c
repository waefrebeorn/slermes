/* gate: rollback_interrupted_preflight_display_tokens */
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
        WCUP_BEGIN("rollback_interrupted_preflight_display_tokens");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            long long last = (long long)(json_obj_get(fx, "last") && json_obj_get(fx, "last")->type == JSON_NUMBER ? json_obj_get(fx, "last")->num_val : 0.0);
            long long snap = (long long)(json_obj_get(fx, "snapshot") && json_obj_get(fx, "snapshot")->type == JSON_NUMBER ? json_obj_get(fx, "snapshot")->num_val : 0.0);
            long long out = ((json_obj_get(fx, "awaiting") && json_obj_get(fx, "awaiting")->type == JSON_BOOL && json_obj_get(fx, "awaiting")->bool_val ? 1 : 0) && last == -1) ? last : snap;
            snprintf(pack, sizeof(pack), "%lld", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("rollback_interrupted_preflight_display_tokens");
    }
    return 0;
}
