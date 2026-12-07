/* gate: _mark_compression_blocked_transient */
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
        WCUP_BEGIN("_mark_compression_blocked_transient");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *reason = (json_obj_get(fx, "reason") && json_obj_get(fx, "reason")->type == JSON_STRING ? json_obj_get(fx, "reason")->str_val : NULL);
            if (reason && (strncmp(reason, "cooldown", 8) == 0 || strncmp(reason, "structural_backoff", 18) == 0)) snprintf(pack, sizeof(pack), "%s", reason);
            else snprintf(pack, sizeof(pack), "unset");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_mark_compression_blocked_transient");
    }
    return 0;
}
