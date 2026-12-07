/* gate: _gateway_run_args_for_profile */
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
        WCUP_BEGIN("_gateway_run_args_for_profile");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *profile = (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL);
            char joined[1024] = "ROOT";
            if (profile && strcmp(profile, "default") != 0) {
                strncat(joined, " --profile ", sizeof(joined) - strlen(joined) - 1);
                strncat(joined, profile, sizeof(joined) - strlen(joined) - 1);
            }
            strncat(joined, " gateway run --replace", sizeof(joined) - strlen(joined) - 1);
            snprintf(pack, sizeof(pack), "%s", joined);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_run_args_for_profile");
    }
    return 0;
}
