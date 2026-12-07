/* gate: prompt_linux_gateway_install_scope */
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
        WCUP_BEGIN("prompt_linux_gateway_install_scope");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            long long choice = (long long)(json_obj_get(fx, "choice") && json_obj_get(fx, "choice")->type == JSON_NUMBER ? json_obj_get(fx, "choice")->num_val : 0.0);
            int is_root = (json_obj_get(fx, "is_root") && json_obj_get(fx, "is_root")->type == JSON_BOOL && json_obj_get(fx, "is_root")->bool_val ? 1 : 0);
            const char *val = "none";
            if (is_root) {
                if (choice == 0) val = "user";
                else if (choice == 1) val = "system";
            } else {
                if (choice == 0) val = "user";
            }
            snprintf(pack, sizeof(pack), "%s|%d", val, (!is_root && choice == 0) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("prompt_linux_gateway_install_scope");
    }
    return 0;
}
