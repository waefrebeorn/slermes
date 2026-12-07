/* gate: _get_process_start_time */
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
        WCUP_BEGIN("_get_process_start_time");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            long long ticks = (long long)(json_obj_get(fx, "stdlib_ticks") && json_obj_get(fx, "stdlib_ticks")->type == JSON_NUMBER ? json_obj_get(fx, "stdlib_ticks")->num_val : 0.0);
            if (ticks > 0) snprintf(pack, sizeof(pack), "%lld", ticks);
            else if ((json_obj_get(fx, "psutil_ok") && json_obj_get(fx, "psutil_ok")->type == JSON_BOOL && json_obj_get(fx, "psutil_ok")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "%lld", (long long)((json_obj_get(fx, "birth") && json_obj_get(fx, "birth")->type == JSON_NUMBER ? json_obj_get(fx, "birth")->num_val : 0.0) * 100 + 0.5));
            else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_process_start_time");
    }
    return 0;
}
