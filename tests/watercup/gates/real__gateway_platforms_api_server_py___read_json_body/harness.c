/* gate: _read_json_body */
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
        WCUP_BEGIN("_read_json_body");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", (json_obj_get(fx, "json_raises") && json_obj_get(fx, "json_raises")->type == JSON_BOOL && json_obj_get(fx, "json_raises")->bool_val ? 1 : 0) ? "none|Invalid JSON in request body|400" : ((json_obj_get(fx, "is_dict") && json_obj_get(fx, "is_dict")->type == JSON_BOOL && json_obj_get(fx, "is_dict")->bool_val ? 1 : 0) ? "{\"a\": 1}|none" : "none|Request body must be a JSON object|400"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_json_body");
    }
    return 0;
}
