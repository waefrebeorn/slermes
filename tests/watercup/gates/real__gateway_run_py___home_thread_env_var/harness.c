/* gate: _home_thread_env_var */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_home_target_core(const char *plugin_var, const char *platform_name, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_home_thread_env_var");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char hv[256];
        gw_home_target_core((json_obj_get(fx, "plugin") && json_obj_get(fx, "plugin")->type == JSON_STRING ? json_obj_get(fx, "plugin")->str_val : NULL), (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), hv, sizeof(hv));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s_THREAD_ID", hv);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_home_thread_env_var");
    }
    return 0;
}
