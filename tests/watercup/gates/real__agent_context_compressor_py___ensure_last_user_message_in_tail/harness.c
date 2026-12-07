/* gate: _ensure_last_user_message_in_tail */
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
        WCUP_BEGIN("_ensure_last_user_message_in_tail");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            long long last_user = (long long)(json_obj_get(fx, "last_user_idx") && json_obj_get(fx, "last_user_idx")->type == JSON_NUMBER ? json_obj_get(fx, "last_user_idx")->num_val : 0.0);
            long long cut = (long long)(json_obj_get(fx, "cut_idx") && json_obj_get(fx, "cut_idx")->type == JSON_NUMBER ? json_obj_get(fx, "cut_idx")->num_val : 0.0);
            long long head_end = (long long)(json_obj_get(fx, "head_end") && json_obj_get(fx, "head_end")->type == JSON_NUMBER ? json_obj_get(fx, "head_end")->num_val : 0.0);
            long long pair_end = (long long)(json_obj_get(fx, "pair_end") && json_obj_get(fx, "pair_end")->type == JSON_NUMBER ? json_obj_get(fx, "pair_end")->num_val : 0.0);
            long long result;
            if (last_user < 0 || last_user >= cut) {
                result = cut;
            } else {
                long long adjusted = last_user > head_end + 1 ? last_user : head_end + 1;
                if (adjusted > last_user) {
                    long long cand = pair_end > head_end + 1 ? pair_end : head_end + 1;
                    result = cand;
                } else {
                    result = adjusted;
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
        WCUP_END("_ensure_last_user_message_in_tail");
    }
    return 0;
}
