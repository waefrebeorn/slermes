/* gate: _fail_relay_auxiliary_call */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_relay_fail_core(int is_cancellation);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fail_relay_auxiliary_call");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_relay_fail_core((json_obj_get(fx, "cancel") && json_obj_get(fx, "cancel")->type == JSON_BOOL && json_obj_get(fx, "cancel")->bool_val ? 1 : 0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fail_relay_auxiliary_call");
    }
    return 0;
}
