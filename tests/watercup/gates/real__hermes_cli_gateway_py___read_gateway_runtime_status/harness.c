/* gate: _read_gateway_runtime_status */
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
        WCUP_BEGIN("_read_gateway_runtime_status");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *st = json_obj_get(fx, "state");
            if (st && st->type == JSON_OBJECT) {
                json_t *gs = json_obj_get(st, "gateway_state");
                snprintf(pack, sizeof(pack), "dict|%s", (gs && gs->type == JSON_STRING) ? gs->str_val : "none");
            } else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_gateway_runtime_status");
    }
    return 0;
}
