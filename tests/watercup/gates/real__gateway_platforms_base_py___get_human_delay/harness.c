/* gate: _get_human_delay */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern double gw_human_delay_core(int has_bounds, double lo_ms, double hi_ms, double uniform_result);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_human_delay");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        double r = gw_human_delay_core((json_obj_get(fx, "has_bounds") && json_obj_get(fx, "has_bounds")->type == JSON_BOOL && json_obj_get(fx, "has_bounds")->bool_val ? 1 : 0), (json_obj_get(fx, "lo") && json_obj_get(fx, "lo")->type == JSON_NUMBER ? json_obj_get(fx, "lo")->num_val : 0.0), (json_obj_get(fx, "hi") && json_obj_get(fx, "hi")->type == JSON_NUMBER ? json_obj_get(fx, "hi")->num_val : 0.0), (json_obj_get(fx, "uniform") && json_obj_get(fx, "uniform")->type == JSON_NUMBER ? json_obj_get(fx, "uniform")->num_val : 0.0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_human_delay");
    }
    return 0;
}
