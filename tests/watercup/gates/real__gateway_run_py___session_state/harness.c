/* gate: _session_state */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_session_state_core(int exists, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_session_state");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ss[64];
        gw_session_state_core((json_obj_get(fx, "exists") && json_obj_get(fx, "exists")->type == JSON_BOOL && json_obj_get(fx, "exists")->bool_val ? 1 : 0), ss, sizeof(ss));
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", ss);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_state");
    }
    return 0;
}
