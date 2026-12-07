/* gate: cache_image_from_bytes */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_looks_image_core(int magic_kind, int ftyp_brand_ok);
extern void gw_cache_image_core(int too_large, long long size, long long limit, const char *media_type, int magic_ok, const char *ext, const char *uuid12, const char *dir_token, const char *snippet, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cache_image_from_bytes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ci[1024];
        gw_cache_image_core((json_obj_get(fx, "too_large") && json_obj_get(fx, "too_large")->type == JSON_BOOL && json_obj_get(fx, "too_large")->bool_val ? 1 : 0), (long long)(json_obj_get(fx, "size") && json_obj_get(fx, "size")->type == JSON_NUMBER ? json_obj_get(fx, "size")->num_val : 0.0), (long long)(json_obj_get(fx, "limit") && json_obj_get(fx, "limit")->type == JSON_NUMBER ? json_obj_get(fx, "limit")->num_val : 0.0), "image",
            gw_looks_image_core(json_obj_get(fx, "magic_kind") && json_obj_get(fx, "magic_kind")->type == JSON_NUMBER ? (int)json_obj_get(fx, "magic_kind")->num_val : 6, json_obj_get(fx, "ftyp_ok") && json_obj_get(fx, "ftyp_ok")->type == JSON_BOOL && json_obj_get(fx, "ftyp_ok")->bool_val ? 1 : 0) ? 1 : 0,
            (json_obj_get(fx, "ext") && json_obj_get(fx, "ext")->type == JSON_STRING ? json_obj_get(fx, "ext")->str_val : NULL), "0123456789ab", "ROOT/images", (json_obj_get(fx, "snippet") && json_obj_get(fx, "snippet")->type == JSON_STRING ? json_obj_get(fx, "snippet")->str_val : NULL), ci, sizeof(ci));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", ci);
        WCUP_VALSTR(pack);
        fprintf(stderr, "PACK=%s\n", pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cache_image_from_bytes");
    }
    return 0;
}
