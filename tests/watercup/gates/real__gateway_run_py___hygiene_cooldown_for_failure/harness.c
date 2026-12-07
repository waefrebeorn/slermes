/* gate: _hygiene_cooldown_for_failure */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_hygiene_cooldown_core(int has_state, long long state_streak, int has_store, long long store_return, int store_raises, double base, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_hygiene_cooldown_for_failure");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char hc[128];
        json_t *stv = fx ? json_obj_get(fx, "state_streak") : NULL;
        json_t *srv = fx ? json_obj_get(fx, "store_return") : NULL;
        gw_hygiene_cooldown_core(
            stv && stv->type == JSON_NUMBER ? 1 : 0,
            stv && stv->type == JSON_NUMBER ? (long long)stv->num_val : 0,
            json_obj_get(fx, "has_store") && json_obj_get(fx, "has_store")->type == JSON_BOOL && json_obj_get(fx, "has_store")->bool_val ? 1 : 0,
            srv && srv->type == JSON_NUMBER ? (long long)srv->num_val : 0,
            (json_obj_get(fx, "store_raises") && json_obj_get(fx, "store_raises")->type == JSON_BOOL && json_obj_get(fx, "store_raises")->bool_val ? 1 : 0),
            (json_obj_get(fx, "base") && json_obj_get(fx, "base")->type == JSON_NUMBER ? json_obj_get(fx, "base")->num_val : 0.0), hc, sizeof(hc));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", hc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_hygiene_cooldown_for_failure");
    }
    return 0;
}
