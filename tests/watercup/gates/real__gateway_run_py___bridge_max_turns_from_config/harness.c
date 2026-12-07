/* gate: _bridge_max_turns_from_config */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_bridge_env_core(int scoped, int exists, int load_raises, const json_t *agent_cfg, const json_t *sessions_cfg, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_bridge_max_turns_from_config");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char be[1024];
        gw_bridge_env_core((json_obj_get(fx, "scoped") && json_obj_get(fx, "scoped")->type == JSON_BOOL && json_obj_get(fx, "scoped")->bool_val ? 1 : 0), (json_obj_get(fx, "exists") && json_obj_get(fx, "exists")->type == JSON_BOOL && json_obj_get(fx, "exists")->bool_val ? 1 : 0), (json_obj_get(fx, "load_raises") && json_obj_get(fx, "load_raises")->type == JSON_BOOL && json_obj_get(fx, "load_raises")->bool_val ? 1 : 0), json_obj_get(fx, "agent"), json_obj_get(fx, "sessions"), be, sizeof(be));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", be);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_bridge_max_turns_from_config");
    }
    return 0;
}
