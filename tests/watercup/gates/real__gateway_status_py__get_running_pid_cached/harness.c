/* gate: get_running_pid_cached */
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
        WCUP_BEGIN("get_running_pid_cached");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if (!(json_obj_get(fx, "sig_exists") && json_obj_get(fx, "sig_exists")->type == JSON_BOOL && json_obj_get(fx, "sig_exists")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "none|%d", 1);
            else snprintf(pack, sizeof(pack), "%lld|%d", (long long)(json_obj_get(fx, "underlying_pid") && json_obj_get(fx, "underlying_pid")->type == JSON_NUMBER ? json_obj_get(fx, "underlying_pid")->num_val : 0.0), 1);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_running_pid_cached");
    }
    return 0;
}
