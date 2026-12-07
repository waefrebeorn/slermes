/* gate: _build_pid_record */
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
        WCUP_BEGIN("_build_pid_record");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            long long pid = (long long)(json_obj_get(fx, "pid") && json_obj_get(fx, "pid")->type == JSON_NUMBER ? json_obj_get(fx, "pid")->num_val : 0.0);
            double start = (json_obj_get(fx, "start_time") && json_obj_get(fx, "start_time")->type == JSON_NUMBER ? json_obj_get(fx, "start_time")->num_val : 0.0);
            json_t *argv = json_obj_get(fx, "argv");
            const char *home = (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL);
            char joined[512] = "";
            int first = 1;
            if (argv && argv->type == JSON_ARRAY)
                for (size_t i = 0; i < argv->c.count; i++) {
                    json_t *av = argv->c.items[i];
                    if (!av || av->type != JSON_STRING) continue;
                    if (!first) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                    strncat(joined, av->str_val, sizeof(joined) - strlen(joined) - 1);
                    first = 0;
                }
            snprintf(pack, sizeof(pack), "%lld|hermes-gateway|%s|%g|%s|ns1", pid, joined, start, home ? home : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_pid_record");
    }
    return 0;
}
