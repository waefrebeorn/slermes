/* gate: _init_cached_agent_for_turn */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_init_cached_core(int depth, int has_flush_attr, int ts_fresh, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_init_cached_agent_for_turn");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ic[512];
        gw_init_cached_core(json_obj_get(fx, "depth") && json_obj_get(fx, "depth")->type == JSON_NUMBER ? (int)json_obj_get(fx, "depth")->num_val : 0,
            (json_obj_get(fx, "has_flush") && json_obj_get(fx, "has_flush")->type == JSON_BOOL && json_obj_get(fx, "has_flush")->bool_val ? 1 : 0), 1, ic, sizeof(ic));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", ic);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_init_cached_agent_for_turn");
    }
    return 0;
}
