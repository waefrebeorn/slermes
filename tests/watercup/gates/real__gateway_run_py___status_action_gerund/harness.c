/* gate: _status_action_gerund */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_running_items_core(const json_t *entries, int filter_sentinel, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_status_action_gerund");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "restart") && json_obj_get(fx, "restart")->type == JSON_BOOL && json_obj_get(fx, "restart")->bool_val ? 1 : 0) ? "restarting" : "shutting down");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_status_action_gerund");
    }
    return 0;
}
