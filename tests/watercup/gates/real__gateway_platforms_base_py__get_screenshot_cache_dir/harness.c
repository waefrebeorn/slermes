/* gate: get_screenshot_cache_dir */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_get_dir_core(int const_patched, const char *const_path, const char *hermes_path, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_screenshot_cache_dir");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char gd[1024];
        gw_get_dir_core((json_obj_get(fx, "patched") && json_obj_get(fx, "patched")->type == JSON_BOOL && json_obj_get(fx, "patched")->bool_val ? 1 : 0), (json_obj_get(fx, "const_path") && json_obj_get(fx, "const_path")->type == JSON_STRING ? json_obj_get(fx, "const_path")->str_val : NULL), (json_obj_get(fx, "hermes_path") && json_obj_get(fx, "hermes_path")->type == JSON_STRING ? json_obj_get(fx, "hermes_path")->str_val : NULL), gd, sizeof(gd));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", gd);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_screenshot_cache_dir");
    }
    return 0;
}
