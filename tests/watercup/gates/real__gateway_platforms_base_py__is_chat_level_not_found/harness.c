/* gate: is_chat_level_not_found */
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
        WCUP_BEGIN("is_chat_level_not_found");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d", (!(json_obj_get(fx, "sub_present") && json_obj_get(fx, "sub_present")->type == JSON_BOOL && json_obj_get(fx, "sub_present")->bool_val ? 1 : 0) && (json_obj_get(fx, "chat_present") && json_obj_get(fx, "chat_present")->type == JSON_BOOL && json_obj_get(fx, "chat_present")->bool_val ? 1 : 0)) ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("is_chat_level_not_found");
    }
    return 0;
}
