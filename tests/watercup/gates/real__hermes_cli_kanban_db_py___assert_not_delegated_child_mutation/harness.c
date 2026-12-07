/* gate: _assert_not_delegated_child_mutation */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_assert_not_delegated_child_mutation");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "fenced") && json_obj_get(fx, "fenced")->type == JSON_BOOL && json_obj_get(fx, "fenced")->bool_val ? 1 : 0) ? "raise:PermissionError" : "ok");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_assert_not_delegated_child_mutation");
    }
    return 0;
}
