/* gate: get_chat_info */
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
        WCUP_BEGIN("get_chat_info");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "API Server|api|%s|%lld", (json_obj_get(fx, "host") && json_obj_get(fx, "host")->type == JSON_STRING ? json_obj_get(fx, "host")->str_val : NULL) ? (json_obj_get(fx, "host") && json_obj_get(fx, "host")->type == JSON_STRING ? json_obj_get(fx, "host")->str_val : NULL) : "", (long long)(json_obj_get(fx, "port") && json_obj_get(fx, "port")->type == JSON_NUMBER ? json_obj_get(fx, "port")->num_val : 0.0));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_chat_info");
    }
    return 0;
}
