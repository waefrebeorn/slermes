/* gate: _is_fresh_gateway_interruption */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_fresh_core(int has_ts, double ts, int has_window, double window_in, double now);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_fresh_gateway_interruption");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "ts") : NULL;
        json_t *wv = fx ? json_obj_get(fx, "window") : NULL;
        int r = gw_fresh_core(tv && tv->type == JSON_NUMBER ? 1 : 0,
                              tv && tv->type == JSON_NUMBER ? tv->num_val : 0.0,
                              wv && wv->type == JSON_NUMBER ? 1 : 0,
                              wv && wv->type == JSON_NUMBER ? wv->num_val : 0.0,
                              (json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_fresh_gateway_interruption");
    }
    return 0;
}
