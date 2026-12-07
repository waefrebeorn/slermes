/* gate: _readiness_work_counts */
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
        WCUP_BEGIN("_readiness_work_counts");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *st = json_obj_get(fx, "statuses");
            long long active = 0;
            if (st && st->type == JSON_ARRAY)
                for (size_t i = 0; i < st->c.count; i++) {
                    json_t *it = st->c.items[i];
                    const char *sv = (it && it->type == JSON_STRING) ? it->str_val : "";
                    if (!strcmp(sv, "queued") || !strcmp(sv, "running") || !strcmp(sv, "waiting_for_approval") || !strcmp(sv, "stopping")) active++;
                }
            snprintf(pack, sizeof(pack), "%lld|%lld|%lld", active, (long long)(json_obj_get(fx, "queue_depth") && json_obj_get(fx, "queue_depth")->type == JSON_NUMBER ? json_obj_get(fx, "queue_depth")->num_val : 0.0), (long long)(json_obj_get(fx, "delegations") && json_obj_get(fx, "delegations")->type == JSON_NUMBER ? json_obj_get(fx, "delegations")->num_val : 0.0));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_readiness_work_counts");
    }
    return 0;
}
