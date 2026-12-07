/* gate: validate_inbound_media_size */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_validate_inbound_core(long long size, int has_max, long long max_bytes, const char *media_type, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("validate_inbound_media_size");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char vi[512];
        gw_validate_inbound_core((long long)((json_obj_get(fx, "size") && json_obj_get(fx, "size")->type == JSON_NUMBER ? json_obj_get(fx, "size")->num_val : 0.0)), (json_obj_get(fx, "has_max") && json_obj_get(fx, "has_max")->type == JSON_BOOL && json_obj_get(fx, "has_max")->bool_val ? 1 : 0), (long long)(json_obj_get(fx, "max_bytes") && json_obj_get(fx, "max_bytes")->type == JSON_NUMBER ? json_obj_get(fx, "max_bytes")->num_val : 0.0), (json_obj_get(fx, "media_type") && json_obj_get(fx, "media_type")->type == JSON_STRING ? json_obj_get(fx, "media_type")->str_val : NULL), vi, sizeof(vi));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", vi);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("validate_inbound_media_size");
    }
    return 0;
}
