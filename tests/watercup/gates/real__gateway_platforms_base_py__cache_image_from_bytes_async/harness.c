/* gate: cache_image_from_bytes_async */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_cache_image_core(int too_large, long long size, long long limit, const char *media_type, int magic_ok, const char *ext, const char *uuid12, const char *dir_token, const char *snippet, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cache_image_from_bytes_async");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ci[1024];
        gw_cache_image_core(0, 10, 1000000000, "image", 1, (json_obj_get(fx, "ext") && json_obj_get(fx, "ext")->type == JSON_STRING ? json_obj_get(fx, "ext")->str_val : ".jpg"), "0123456789ab", "ROOT/images", "", ci, sizeof(ci));   /* the reference writes INTO get_image_cache_dir(), which the twin patches to <root>/images and normalises to ROOT/images */
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", ci);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cache_image_from_bytes_async");
    }
    return 0;
}
