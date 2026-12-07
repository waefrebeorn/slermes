/* gate: _coerce_request_bool */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_apis_coerce_bool_core(int kind, int bool_val, const char *str_val, double num_val, int default_on);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_request_bool");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d", gw_apis_coerce_bool_core((json_obj_get(fx, "value") ? (json_obj_get(fx, "value")->type == JSON_BOOL ? 0 : json_obj_get(fx, "value")->type == JSON_NULL ? 1 : json_obj_get(fx, "value")->type == JSON_STRING ? 2 : json_obj_get(fx, "value")->type == JSON_NUMBER ? 3 : 4) : 1), (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_BOOL && json_obj_get(fx, "value")->bool_val ? 1 : 0), (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL), (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_NUMBER ? json_obj_get(fx, "value")->num_val : 0.0), (json_obj_get(fx, "default_on") && json_obj_get(fx, "default_on")->type == JSON_BOOL && json_obj_get(fx, "default_on")->bool_val ? 1 : 0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_coerce_request_bool");
    }
    return 0;
}
