/* gate: begin_timeout_cleanup core -- {"ops":[...],"source":[...]} pack outcomes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_cancel_decision_core(const json_t *ops, const json_t *source_results);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("begin_timeout_cleanup");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *ops = fx ? json_obj_get(fx, "ops") : NULL;
        json_t *src = fx ? json_obj_get(fx, "source") : NULL;
        char *rr = auxc_cancel_decision_core(ops, src);
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        free(rr);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("begin_timeout_cleanup");
    }
    return 0;
}
