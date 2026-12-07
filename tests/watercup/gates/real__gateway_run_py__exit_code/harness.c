/* gate: exit_code */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_approval_outcome_core(int kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("exit_code");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
        char pack[128];
        if (!vv || vv->type == JSON_NULL) snprintf(pack, sizeof(pack), "none");
        else if (vv->type == JSON_NUMBER) snprintf(pack, sizeof(pack), "%lld", (long long)vv->num_val);
        else snprintf(pack, sizeof(pack), "%s", vv->str_val ? vv->str_val : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("exit_code");
    }
    return 0;
}
