/* gate: _systemd_main_pid */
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
        WCUP_BEGIN("_systemd_main_pid");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *props = json_obj_get(fx, "props");
            json_t *v = props ? json_obj_get(props, "MainPID") : NULL;
            long long pid = (v && v->type == JSON_STRING) ? atoll(v->str_val) : ((v && v->type == JSON_NUMBER) ? (long long)v->num_val : 0);
            snprintf(pack, sizeof(pack), "%s", pid > 0 ? "" : "none");
            if (pid > 0) snprintf(pack, sizeof(pack), "%lld", pid);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_systemd_main_pid");
    }
    return 0;
}
