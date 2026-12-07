/* gate: _reap_unsupervised_gateway_orphans */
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
        WCUP_BEGIN("_reap_unsupervised_gateway_orphans");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            int supervised = (json_obj_get(fx, "supervised") && json_obj_get(fx, "supervised")->type == JSON_BOOL && json_obj_get(fx, "supervised")->bool_val ? 1 : 0);
            if (supervised) {
                snprintf(pack, sizeof(pack), "False|0|0|0");
            } else {
                json_t *orphans = json_obj_get(fx, "orphans");
                long long kills = 0, markers = 0;
                if (orphans && orphans->type == JSON_ARRAY)
                    for (size_t i = 0; i < orphans->c.count; i++) {
                        json_t *pv = orphans->c.items[i];
                        if (!pv || pv->type != JSON_NUMBER || pv->num_val <= 0) continue;
                        markers++;
                        kills++;
                    }
                snprintf(pack, sizeof(pack), "%s|%lld|%lld|%lld", kills > 0 ? "True" : "False", kills, markers, (long long)(json_obj_get(fx, "force_calls") && json_obj_get(fx, "force_calls")->type == JSON_NUMBER ? json_obj_get(fx, "force_calls")->num_val : 0.0));
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reap_unsupervised_gateway_orphans");
    }
    return 0;
}
