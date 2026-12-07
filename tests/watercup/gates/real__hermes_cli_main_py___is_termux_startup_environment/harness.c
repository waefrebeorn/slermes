/* gate: _is_termux_startup_environment */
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
        WCUP_BEGIN("_is_termux_startup_environment");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *env = json_obj_get(fx, "env");
            int out = 0;
            if (env && env->type == JSON_OBJECT) {
                json_t *tv = json_obj_get(env, "TERMUX_VERSION");
                json_t *pv = json_obj_get(env, "PREFIX");
                const char *prefix = (pv && pv->type == JSON_STRING) ? pv->str_val : "";
                out = (tv && tv->type == JSON_STRING && *tv->str_val) || strstr(prefix, "com.termux/files/usr") || !strncmp(prefix, "/data/data/com.termux/", 22);
            }
            snprintf(pack, sizeof(pack), "%d", out ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_termux_startup_environment");
    }
    return 0;
}
