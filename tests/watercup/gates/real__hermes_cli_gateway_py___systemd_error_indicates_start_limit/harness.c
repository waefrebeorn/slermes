/* gate: _systemd_error_indicates_start_limit */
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
        WCUP_BEGIN("_systemd_error_indicates_start_limit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *stderr_s = (json_obj_get(fx, "stderr") && json_obj_get(fx, "stderr")->type == JSON_STRING ? json_obj_get(fx, "stderr")->str_val : NULL);
            const char *stdout_s = (json_obj_get(fx, "stdout") && json_obj_get(fx, "stdout")->type == JSON_STRING ? json_obj_get(fx, "stdout")->str_val : NULL);
            const char *output_s = (json_obj_get(fx, "output") && json_obj_get(fx, "output")->type == JSON_STRING ? json_obj_get(fx, "output")->str_val : NULL);
            int hit = 0;
            const char *parts[3] = {stderr_s, stdout_s, output_s};
            for (int i = 0; i < 3; i++) {
                if (!parts[i]) continue;
                if (strcasestr(parts[i], "start-limit-hit") || strcasestr(parts[i], "start request repeated too quickly") || strcasestr(parts[i], "start-limit")) hit = 1;
            }
            snprintf(pack, sizeof(pack), "%d", hit);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_systemd_error_indicates_start_limit");
    }
    return 0;
}
