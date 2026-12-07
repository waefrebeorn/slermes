/* gate: _prune_stale_reasoning_replay */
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
        WCUP_BEGIN("_prune_stale_reasoning_replay");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            long long last_user = (long long)(json_obj_get(fx, "last_user_idx") && json_obj_get(fx, "last_user_idx")->type == JSON_NUMBER ? json_obj_get(fx, "last_user_idx")->num_val : 0.0);
            long long pruned = (long long)(json_obj_get(fx, "pruned_count") && json_obj_get(fx, "pruned_count")->type == JSON_NUMBER ? json_obj_get(fx, "pruned_count")->num_val : 0.0);
            snprintf(pack, sizeof(pack), "%lld", last_user < 0 ? 0 : pruned);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prune_stale_reasoning_replay");
    }
    return 0;
}
