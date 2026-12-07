/* gate: get_service_name */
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
        WCUP_BEGIN("get_service_name");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *suffix = (json_obj_get(fx, "suffix") && json_obj_get(fx, "suffix")->type == JSON_STRING ? json_obj_get(fx, "suffix")->str_val : NULL);
            if (suffix && *suffix) snprintf(pack, sizeof(pack), "hermes-gateway-%s", suffix);
            else snprintf(pack, sizeof(pack), "hermes-gateway");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_service_name");
    }
    return 0;
}
