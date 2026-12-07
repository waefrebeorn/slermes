/* gate: _ensure_last_n_user_messages_in_tail */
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
        WCUP_BEGIN("_ensure_last_n_user_messages_in_tail");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            long long cut = (long long)(json_obj_get(fx, "cut_idx") && json_obj_get(fx, "cut_idx")->type == JSON_NUMBER ? json_obj_get(fx, "cut_idx")->num_val : 0.0);
            long long head_end = (long long)(json_obj_get(fx, "head_end") && json_obj_get(fx, "head_end")->type == JSON_NUMBER ? json_obj_get(fx, "head_end")->num_val : 0.0);
            long long nreq = (long long)(json_obj_get(fx, "n") && json_obj_get(fx, "n")->type == JSON_NUMBER ? json_obj_get(fx, "n")->num_val : 0.0);
            long long single = (long long)(json_obj_get(fx, "single_result") && json_obj_get(fx, "single_result")->type == JSON_NUMBER ? json_obj_get(fx, "single_result")->num_val : 0.0);
            json_t *idxs = json_obj_get(fx, "user_indices");
            long long result;
            if (nreq <= 1) {
                result = single;
            } else {
                long long cnt = (idxs && idxs->type == JSON_ARRAY) ? (long long)idxs->c.count : 0;
                if (cnt == 0) {
                    result = cut;
                } else {
                    long long pick = nreq < cnt ? nreq : cnt;
                    json_t *pv = idxs->c.items[pick - 1];
                    long long picked = (pv && pv->type == JSON_NUMBER) ? (long long)pv->num_val : 0;
                    if (picked >= cut) result = cut;
                    else result = picked > head_end + 1 ? picked : head_end + 1;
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
        WCUP_END("_ensure_last_n_user_messages_in_tail");
    }
    return 0;
}
