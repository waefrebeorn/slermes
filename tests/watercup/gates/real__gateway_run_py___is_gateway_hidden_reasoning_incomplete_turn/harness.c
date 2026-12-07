/* gate: _is_gateway_hidden_reasoning_incomplete_turn */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_hidden_incomplete_core(const json_t *result);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_gateway_hidden_reasoning_incomplete_turn");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_hidden_incomplete_core(json_obj_get(fx, "result"));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_gateway_hidden_reasoning_incomplete_turn");
    }
    return 0;
}
