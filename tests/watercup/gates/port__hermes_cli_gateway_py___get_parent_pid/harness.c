/* gate: _get_parent_pid */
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
        WCUP_BEGIN("_get_parent_pid");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            long long pid = (long long)(json_obj_get(fx, "pid") && json_obj_get(fx, "pid")->type == JSON_NUMBER ? json_obj_get(fx, "pid")->num_val : 0.0);
            json_t *pmap = json_obj_get(fx, "ppid_map");
            long long out = 0;
            int have = 0;
            if (pid > 1 && pmap && pmap->type == JSON_OBJECT) {
                char key[32];
                snprintf(key, sizeof(key), "%lld", pid);
                json_t *v = json_obj_get(pmap, key);
                if (v && v->type == JSON_NUMBER && v->num_val > 0) { out = (long long)v->num_val; have = 1; }
            }
            snprintf(pack, sizeof(pack), "%s", have ? "" : "none");
            if (have) snprintf(pack, sizeof(pack), "%lld", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_parent_pid");
    }
    return 0;
}
