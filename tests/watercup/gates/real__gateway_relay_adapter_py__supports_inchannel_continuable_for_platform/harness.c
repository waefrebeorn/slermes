/* gate: supports_inchannel_continuable_for_platform */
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
        WCUP_BEGIN("supports_inchannel_continuable_for_platform");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            if ((json_obj_get(fx, "has_negotiated") && json_obj_get(fx, "has_negotiated")->type == JSON_BOOL && json_obj_get(fx, "has_negotiated")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "%d", (json_obj_get(fx, "negotiated_bit") && json_obj_get(fx, "negotiated_bit")->type == JSON_BOOL && json_obj_get(fx, "negotiated_bit")->bool_val ? 1 : 0));
            else snprintf(pack, sizeof(pack), "%d", (json_obj_get(fx, "scalar_bit") && json_obj_get(fx, "scalar_bit")->type == JSON_BOOL && json_obj_get(fx, "scalar_bit")->bool_val ? 1 : 0));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("supports_inchannel_continuable_for_platform");
    }
    return 0;
}
