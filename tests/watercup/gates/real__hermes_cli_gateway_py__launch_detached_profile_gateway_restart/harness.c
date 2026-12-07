/* gate: launch_detached_profile_gateway_restart */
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
        WCUP_BEGIN("launch_detached_profile_gateway_restart");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            long long pid = (long long)(json_obj_get(fx, "old_pid") && json_obj_get(fx, "old_pid")->type == JSON_NUMBER ? json_obj_get(fx, "old_pid")->num_val : 0.0);
            if (pid <= 0) {
                snprintf(pack, sizeof(pack), "False");
            } else {
                json_t *argv = json_obj_get(fx, "argv");
                char joined[512] = "";
                if (argv && argv->type == JSON_ARRAY)
                    for (size_t i = 0; i < argv->c.count; i++) {
                        json_t *av = argv->c.items[i];
                        if (!av || av->type != JSON_STRING) continue;
                        if (*joined) strncat(joined, " ", sizeof(joined) - strlen(joined) - 1);
                        strncat(joined, av->str_val, sizeof(joined) - strlen(joined) - 1);
                    }
                snprintf(pack, sizeof(pack), "%s|%s", (json_obj_get(fx, "spawn_ok") && json_obj_get(fx, "spawn_ok")->type == JSON_BOOL && json_obj_get(fx, "spawn_ok")->bool_val ? 1 : 0) ? "True" : "False", joined);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("launch_detached_profile_gateway_restart");
    }
    return 0;
}
