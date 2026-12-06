/* gate: _candidate_context_window */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern long auxc_candidate_context_window_core(const json_t *ctx_node);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_candidate_context_window");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cv = fx ? json_obj_get(fx, "ctx") : NULL;
        json_t *rv = fx ? json_obj_get(fx, "raise") : NULL;
        long r = (rv && rv->type == JSON_BOOL && rv->bool_val)
            ? -1 : auxc_candidate_context_window_core(cv);
        char pack[64];
        if (r < 0) snprintf(pack, sizeof(pack), "none"); else snprintf(pack, sizeof(pack), "%ld", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_candidate_context_window");
    }
    return 0;
}
