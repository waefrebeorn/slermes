/* gate: _snapshot_running_agents */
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
        WCUP_BEGIN("_snapshot_running_agents");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ri[4096];
        gw_running_items_core(json_obj_get(fx, "entries"), 1, ri, sizeof(ri));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", ri);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_snapshot_running_agents");
    }
    return 0;
}
