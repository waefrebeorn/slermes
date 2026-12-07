/* gate: user_originated_turn_view */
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
        WCUP_BEGIN("user_originated_turn_view");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *role = (json_obj_get(fx, "role") && json_obj_get(fx, "role")->type == JSON_STRING ? json_obj_get(fx, "role")->str_val : NULL);
            snprintf(pack, sizeof(pack), "%s", (role && strcmp(role, "user") == 0) ? "view" : "None");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("user_originated_turn_view");
    }
    return 0;
}
