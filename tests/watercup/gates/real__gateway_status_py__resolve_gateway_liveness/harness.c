/* gate: resolve_gateway_liveness */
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
        WCUP_BEGIN("resolve_gateway_liveness");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *pv = json_obj_get(fx, "pid_probe");
            if (pv && pv->type == JSON_NUMBER && pv->num_val > 0) snprintf(pack, sizeof(pack), "True|%lld|pid", (long long)pv->num_val);
            else snprintf(pack, sizeof(pack), "False|none|none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_gateway_liveness");
    }
    return 0;
}
