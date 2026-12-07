/* gate: _approval_send_outcome */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_approval_outcome_core(int kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_approval_send_outcome");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *kv = fx ? json_obj_get(fx, "kind") : NULL;
        const char *r = gw_approval_outcome_core(kv && kv->type == JSON_NUMBER ? (int)kv->num_val : -1);
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_approval_send_outcome");
    }
    return 0;
}
