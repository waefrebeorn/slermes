/* gate: _current_max_iterations */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern long long gw_resolve_turn_limit_core(int kind, double num, const char *str);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_current_max_iterations");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "max_turns") : NULL;
        int kind = 0;
        double num = 0.0;
        const char *s = NULL;
        int use_override = 0;
        json_t *ov = fx ? json_obj_get(fx, "override") : NULL;
        if (ov && ov->type == JSON_BOOL && ov->bool_val) use_override = 1;
        json_t *src = use_override ? mv : (fx ? json_obj_get(fx, "env_val") : NULL);
        if (src) {
            if (src->type == JSON_NUMBER) { kind = 2; num = src->num_val; }
            else if (src->type == JSON_BOOL) kind = 1;
            else if (src->type == JSON_STRING) { kind = 3; s = src->str_val; }
            else kind = 4;
        }
        long long r = gw_resolve_turn_limit_core(kind, num, s);
        char pack[128];
        snprintf(pack, sizeof(pack), "%lld", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_current_max_iterations");
    }
    return 0;
}
