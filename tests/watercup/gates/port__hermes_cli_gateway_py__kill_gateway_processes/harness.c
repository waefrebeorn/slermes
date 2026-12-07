/* gate: kill_gateway_processes */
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
        WCUP_BEGIN("kill_gateway_processes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *pids = json_obj_get(fx, "pids");
            long long killed = 0;
            if (pids && pids->type == JSON_ARRAY)
                for (size_t i = 0; i < pids->c.count; i++) {
                    json_t *pv = pids->c.items[i];
                    if (!pv || pv->type != JSON_NUMBER) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    char seg[64];
                    snprintf(seg, sizeof(seg), "%lld:0", (long long)pv->num_val);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                    killed++;
                }
            char tail[32];
            snprintf(tail, sizeof(tail), "|killed:%lld", killed);
            strncat(pack, tail, sizeof(pack) - strlen(pack) - 1);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("kill_gateway_processes");
    }
    return 0;
}
