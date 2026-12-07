/* gate: _find_turn_pair_end */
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
        WCUP_BEGIN("_find_turn_pair_end");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *msgs = json_obj_get(fx, "messages");
            long long user_idx = (long long)(json_obj_get(fx, "user_idx") && json_obj_get(fx, "user_idx")->type == JSON_NUMBER ? json_obj_get(fx, "user_idx")->num_val : 0.0);
            long long result;
            long long n = (msgs && msgs->type == JSON_ARRAY) ? (long long)msgs->c.count : 0;
            long long idx = user_idx + 1;
            if (idx >= n) {
                result = idx;
            } else {
                json_t *m = msgs->c.items[idx];
                json_t *role = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "role") : NULL;
                if (!role || role->type != JSON_STRING || strcmp(role->str_val, "assistant") != 0) {
                    result = idx;
                } else {
                    result = (long long)(json_obj_get(fx, "aligned") && json_obj_get(fx, "aligned")->type == JSON_NUMBER ? json_obj_get(fx, "aligned")->num_val : 0.0);
                }
            }
            snprintf(pack, sizeof(pack), "%lld", result);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_find_turn_pair_end");
    }
    return 0;
}
