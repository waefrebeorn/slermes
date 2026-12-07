/* gate: _capture_gateway_argv */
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
        WCUP_BEGIN("_capture_gateway_argv");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            long long pid = (long long)(json_obj_get(fx, "pid") && json_obj_get(fx, "pid")->type == JSON_NUMBER ? json_obj_get(fx, "pid")->num_val : 0.0);
            json_t *cmap = json_obj_get(fx, "cmdline_map");
            if (pid > 1 && cmap && cmap->type == JSON_OBJECT) {
                char key[32];
                snprintf(key, sizeof(key), "%lld", pid);
                json_t *argv = json_obj_get(cmap, key);
                if (argv && argv->type == JSON_ARRAY && (json_obj_get(fx, "looks_like") && json_obj_get(fx, "looks_like")->type == JSON_BOOL && json_obj_get(fx, "looks_like")->bool_val ? 1 : 0))
                    for (size_t i = 0; i < argv->c.count; i++) {
                        json_t *av = argv->c.items[i];
                        if (!av || av->type != JSON_STRING) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, av->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_capture_gateway_argv");
    }
    return 0;
}
