/* gate: cmd_proxy */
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
        WCUP_BEGIN("cmd_proxy");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            long long rc = (long long)(json_obj_get(fx, "rc") && json_obj_get(fx, "rc")->type == JSON_NUMBER ? json_obj_get(fx, "rc")->num_val : 0.0);
            if (rc != 0) snprintf(pack, sizeof(pack), "exit:%lld", rc);
            else snprintf(pack, sizeof(pack), "ok");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cmd_proxy");
    }
    return 0;
}
