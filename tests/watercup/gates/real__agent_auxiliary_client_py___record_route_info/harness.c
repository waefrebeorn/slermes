/* gate: _record_route_info */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_record_route_info_core(json_t *route_info, const char *provider, const char *model);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_record_route_info");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *ri = json_obj_get(fx, "route_info");
        json_t *copy = ri ? json_copy(ri) : json_object();
        char *rr = auxc_record_route_info_core(copy, (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL), (json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        json_free(copy);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_route_info");
    }
    return 0;
}
