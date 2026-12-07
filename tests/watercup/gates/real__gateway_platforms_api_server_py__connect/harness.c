/* gate: connect */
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
        WCUP_BEGIN("connect");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int avail = (json_obj_get(fx, "aiohttp_available") && json_obj_get(fx, "aiohttp_available")->type == JSON_BOOL && json_obj_get(fx, "aiohttp_available")->bool_val) ? 1 : 0;
            int guard = (json_obj_get(fx, "guard_ok") && json_obj_get(fx, "guard_ok")->type == JSON_BOOL && json_obj_get(fx, "guard_ok")->bool_val) ? 1 : 0;
            if (!avail) snprintf(pack, sizeof(pack), "False");
            else if (guard) snprintf(pack, sizeof(pack), "True");
            else snprintf(pack, sizeof(pack), "fatal:api_server_key_invalid");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("connect");
    }
    return 0;
}
