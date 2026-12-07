/* gate: _with_format_hints_for_platform */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_with_format_hints_for_platform");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *desc = (json_obj_get(fx, "negotiated_label") && json_obj_get(fx, "negotiated_label")->type == JSON_STRING ? json_obj_get(fx, "negotiated_label")->str_val : NULL);
            const char *use = desc;
            if (!use) {
                const char *plat = (json_obj_get(fx, "platform_value") && json_obj_get(fx, "platform_value")->type == JSON_STRING ? json_obj_get(fx, "platform_value")->str_val : NULL);
                const char *splat = (json_obj_get(fx, "scalar_platform") && json_obj_get(fx, "scalar_platform")->type == JSON_STRING ? json_obj_get(fx, "scalar_platform")->str_val : NULL);
                if (plat && splat && strcmp(plat, splat) == 0) use = (json_obj_get(fx, "scalar_label") && json_obj_get(fx, "scalar_label")->type == JSON_STRING ? json_obj_get(fx, "scalar_label")->str_val : NULL);
            }
            snprintf(pack, sizeof(pack), "%s", use ? use : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_with_format_hints_for_platform");
    }
    return 0;
}
