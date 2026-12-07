/* gate: has_process_service_mismatch */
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
        WCUP_BEGIN("has_process_service_mismatch");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int installed = (json_obj_get(fx, "service_installed") && json_obj_get(fx, "service_installed")->type == JSON_BOOL && json_obj_get(fx, "service_installed")->bool_val ? 1 : 0);
            int running = (json_obj_get(fx, "service_running") && json_obj_get(fx, "service_running")->type == JSON_BOOL && json_obj_get(fx, "service_running")->bool_val ? 1 : 0);
            long long npids = (long long)(json_obj_get(fx, "npids") && json_obj_get(fx, "npids")->type == JSON_NUMBER ? json_obj_get(fx, "npids")->num_val : 0.0);
            int is_running = running || npids > 0;
            snprintf(pack, sizeof(pack), "%d", (installed && is_running && !running) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("has_process_service_mismatch");
    }
    return 0;
}
