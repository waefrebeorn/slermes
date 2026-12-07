/* gate: _has_platform_display_override */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_has_display_override_core(const json_t *user_config, const char *platform_key, const char *setting);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_has_platform_display_override");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_has_display_override_core(json_obj_get(fx, "cfg"), (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "setting") && json_obj_get(fx, "setting")->type == JSON_STRING ? json_obj_get(fx, "setting")->str_val : NULL));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_has_platform_display_override");
    }
    return 0;
}
