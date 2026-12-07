/* gate: _apply_threshold_tokens_cap */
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
        WCUP_BEGIN("_apply_threshold_tokens_cap");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            long long thr = (long long)(json_obj_get(fx, "threshold") && json_obj_get(fx, "threshold")->type == JSON_NUMBER ? json_obj_get(fx, "threshold")->num_val : 0.0);
            long long cap = (long long)(json_obj_get(fx, "cap") && json_obj_get(fx, "cap")->type == JSON_NUMBER ? json_obj_get(fx, "cap")->num_val : 0.0);
            long long aux = (long long)(json_obj_get(fx, "aux_ceiling") && json_obj_get(fx, "aux_ceiling")->type == JSON_NUMBER ? json_obj_get(fx, "aux_ceiling")->num_val : 0.0);
            int aux_present = (json_obj_get(fx, "has_cap") && json_obj_get(fx, "has_cap")->type == JSON_BOOL && json_obj_get(fx, "has_cap")->bool_val ? 1 : 0);
            if ((json_obj_get(fx, "has_cap") && json_obj_get(fx, "has_cap")->type == JSON_BOOL && json_obj_get(fx, "has_cap")->bool_val ? 1 : 0) && cap < thr) thr = cap;
            if (aux_present && aux > 0 && aux < thr) thr = aux;
            snprintf(pack, sizeof(pack), "%lld", thr);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_threshold_tokens_cap");
    }
    return 0;
}
