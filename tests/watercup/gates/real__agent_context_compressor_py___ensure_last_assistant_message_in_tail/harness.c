/* gate: _ensure_last_assistant_message_in_tail */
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
        WCUP_BEGIN("_ensure_last_assistant_message_in_tail");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            long long last_asst = (long long)(json_obj_get(fx, "last_asst_idx") && json_obj_get(fx, "last_asst_idx")->type == JSON_NUMBER ? json_obj_get(fx, "last_asst_idx")->num_val : 0.0);
            long long cut = (long long)(json_obj_get(fx, "cut_idx") && json_obj_get(fx, "cut_idx")->type == JSON_NUMBER ? json_obj_get(fx, "cut_idx")->num_val : 0.0);
            long long head_end = (long long)(json_obj_get(fx, "head_end") && json_obj_get(fx, "head_end")->type == JSON_NUMBER ? json_obj_get(fx, "head_end")->num_val : 0.0);
            long long aligned = (long long)(json_obj_get(fx, "aligned") && json_obj_get(fx, "aligned")->type == JSON_NUMBER ? json_obj_get(fx, "aligned")->num_val : 0.0);
            long long result;
            if (last_asst < 0 || last_asst >= cut) result = cut;
            else result = aligned > head_end + 1 ? aligned : head_end + 1;
            snprintf(pack, sizeof(pack), "%lld", result);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_last_assistant_message_in_tail");
    }
    return 0;
}
