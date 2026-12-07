/* gate: _descriptor_for_chat */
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
        WCUP_BEGIN("_descriptor_for_chat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *plat = (json_obj_get(fx, "chat_platform") && json_obj_get(fx, "chat_platform")->type == JSON_STRING ? json_obj_get(fx, "chat_platform")->str_val : NULL);
            const char *per = (json_obj_get(fx, "per_platform_label") && json_obj_get(fx, "per_platform_label")->type == JSON_STRING ? json_obj_get(fx, "per_platform_label")->str_val : NULL);
            const char *primary = (json_obj_get(fx, "primary_label") && json_obj_get(fx, "primary_label")->type == JSON_STRING ? json_obj_get(fx, "primary_label")->str_val : NULL);
            if (plat && per) snprintf(pack, sizeof(pack), "%s", per);
            else snprintf(pack, sizeof(pack), "%s", primary ? primary : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_descriptor_for_chat");
    }
    return 0;
}
