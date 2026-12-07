/* gate: install_linux_gateway_from_setup */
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
        WCUP_BEGIN("install_linux_gateway_from_setup");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *scope = (json_obj_get(fx, "scope") && json_obj_get(fx, "scope")->type == JSON_STRING ? json_obj_get(fx, "scope")->str_val : NULL);
            if (!scope || !strcmp(scope, "none")) snprintf(pack, sizeof(pack), "none|False");
            else if (!strcmp(scope, "user")) snprintf(pack, sizeof(pack), "user|%s", (json_obj_get(fx, "refuses") && json_obj_get(fx, "refuses")->type == JSON_BOOL && json_obj_get(fx, "refuses")->bool_val ? 1 : 0) ? "False" : "True");
            else snprintf(pack, sizeof(pack), "%s|other", scope);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("install_linux_gateway_from_setup");
    }
    return 0;
}
