/* gate: validate_media_delivery_path */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_validate_core(int enabled, int normalized_empty, int not_absolute, const char *resolved, int is_file, int env_basename, int under_allowed, int strict, int denied, int recent_ok);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("validate_media_delivery_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_validate_core((json_obj_get(fx, "enabled") && json_obj_get(fx, "enabled")->type == JSON_BOOL && json_obj_get(fx, "enabled")->bool_val ? 1 : 0), (json_obj_get(fx, "normalized_empty") && json_obj_get(fx, "normalized_empty")->type == JSON_BOOL && json_obj_get(fx, "normalized_empty")->bool_val ? 1 : 0), (json_obj_get(fx, "not_absolute") && json_obj_get(fx, "not_absolute")->type == JSON_BOOL && json_obj_get(fx, "not_absolute")->bool_val ? 1 : 0), (json_obj_get(fx, "resolved") && json_obj_get(fx, "resolved")->type == JSON_STRING ? json_obj_get(fx, "resolved")->str_val : NULL), (json_obj_get(fx, "is_file") && json_obj_get(fx, "is_file")->type == JSON_BOOL && json_obj_get(fx, "is_file")->bool_val ? 1 : 0), (json_obj_get(fx, "env_base") && json_obj_get(fx, "env_base")->type == JSON_BOOL && json_obj_get(fx, "env_base")->bool_val ? 1 : 0), (json_obj_get(fx, "under_allowed") && json_obj_get(fx, "under_allowed")->type == JSON_BOOL && json_obj_get(fx, "under_allowed")->bool_val ? 1 : 0), (json_obj_get(fx, "strict") && json_obj_get(fx, "strict")->type == JSON_BOOL && json_obj_get(fx, "strict")->bool_val ? 1 : 0), (json_obj_get(fx, "denied") && json_obj_get(fx, "denied")->type == JSON_BOOL && json_obj_get(fx, "denied")->bool_val ? 1 : 0), (json_obj_get(fx, "recent") && json_obj_get(fx, "recent")->type == JSON_BOOL && json_obj_get(fx, "recent")->bool_val ? 1 : 0));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("validate_media_delivery_path");
    }
    return 0;
}
