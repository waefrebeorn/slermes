/* gate: _peek_session_state */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_peek_state_core(int found, long long size, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_peek_session_state");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pk[128];
        json_t *szv = fx ? json_obj_get(fx, "size") : NULL;
        gw_peek_state_core((json_obj_get(fx, "found") && json_obj_get(fx, "found")->type == JSON_BOOL && json_obj_get(fx, "found")->bool_val ? 1 : 0), szv && szv->type == JSON_NUMBER ? (long long)szv->num_val : 0, pk, sizeof(pk));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", pk);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_peek_session_state");
    }
    return 0;
}
