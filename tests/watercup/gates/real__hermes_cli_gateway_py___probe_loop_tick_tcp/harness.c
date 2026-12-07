/* gate: _probe_loop_tick_tcp */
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
        WCUP_BEGIN("_probe_loop_tick_tcp");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *pv = json_obj_get(fx, "port");
            long long port = (pv && pv->type == JSON_NUMBER) ? (long long)pv->num_val : -1;
            if (!pv || pv->type != JSON_NUMBER || port <= 0 || port > 65535)
                snprintf(pack, sizeof(pack), "none");
            else {
                const char *res = (json_obj_get(fx, "result") && json_obj_get(fx, "result")->type == JSON_STRING ? json_obj_get(fx, "result")->str_val : NULL);
                double to = (json_obj_get(fx, "timeout") && json_obj_get(fx, "timeout")->type == JSON_NUMBER ? json_obj_get(fx, "timeout")->num_val : 0.0);
                snprintf(pack, sizeof(pack), "%s|127.0.0.1:%lld|%g", res ? res : "none", port, to);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_probe_loop_tick_tcp");
    }
    return 0;
}
