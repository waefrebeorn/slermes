/* gate: _compute_summary_budget */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern long long gw_ctx_summary_budget_core(long long content_tokens, long long max_summary_tokens);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_compute_summary_budget");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%lld", gw_ctx_summary_budget_core((long long)(json_obj_get(fx, "content_tokens") && json_obj_get(fx, "content_tokens")->type == JSON_NUMBER ? json_obj_get(fx, "content_tokens")->num_val : 0.0), (long long)(json_obj_get(fx, "max_summary_tokens") && json_obj_get(fx, "max_summary_tokens")->type == JSON_NUMBER ? json_obj_get(fx, "max_summary_tokens")->num_val : 0.0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_compute_summary_budget");
    }
    return 0;
}
