/* gate: _parse_nonnegative_int */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern long long gw_apis_parse_nonneg_core(int kind, double num_val, const char *str_val, long long default_v, long long maximum);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_nonnegative_int");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%lld", gw_apis_parse_nonneg_core((json_obj_get(fx, "value") ? (json_obj_get(fx, "value")->type == JSON_BOOL ? 0 : json_obj_get(fx, "value")->type == JSON_NULL ? 1 : json_obj_get(fx, "value")->type == JSON_STRING ? 2 : json_obj_get(fx, "value")->type == JSON_NUMBER ? 3 : 4) : 1), (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_BOOL ? (json_obj_get(fx, "value")->bool_val ? 1.0 : 0.0) : (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_NUMBER ? json_obj_get(fx, "value")->num_val : 0.0)), (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL), (long long)(json_obj_get(fx, "default_v") && json_obj_get(fx, "default_v")->type == JSON_NUMBER ? json_obj_get(fx, "default_v")->num_val : 0.0), (long long)(json_obj_get(fx, "maximum") && json_obj_get(fx, "maximum")->type == JSON_NUMBER ? json_obj_get(fx, "maximum")->num_val : 0.0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_nonnegative_int");
    }
    return 0;
}
