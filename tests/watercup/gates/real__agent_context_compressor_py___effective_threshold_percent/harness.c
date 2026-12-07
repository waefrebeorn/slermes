/* gate: _effective_threshold_percent */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern double gw_ctx_effective_pct_core(long long context_length, double threshold_percent);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_effective_threshold_percent");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", gw_ctx_effective_pct_core((long long)(json_obj_get(fx, "context_length") && json_obj_get(fx, "context_length")->type == JSON_NUMBER ? json_obj_get(fx, "context_length")->num_val : 0.0), (json_obj_get(fx, "threshold_percent") && json_obj_get(fx, "threshold_percent")->type == JSON_NUMBER ? json_obj_get(fx, "threshold_percent")->num_val : 0.0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_effective_threshold_percent");
    }
    return 0;
}
