/* gate: _run_systemctl */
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
        WCUP_BEGIN("_run_systemctl");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            if ((json_obj_get(fx, "raise_fnf") && json_obj_get(fx, "raise_fnf")->type == JSON_BOOL && json_obj_get(fx, "raise_fnf")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "raise:SystemctlUnavailableError");
            else snprintf(pack, sizeof(pack), "rc:%lld|%s", (long long)(json_obj_get(fx, "returncode") && json_obj_get(fx, "returncode")->type == JSON_NUMBER ? json_obj_get(fx, "returncode")->num_val : 0.0), (json_obj_get(fx, "cmd0") && json_obj_get(fx, "cmd0")->type == JSON_STRING ? json_obj_get(fx, "cmd0")->str_val : NULL) ? (json_obj_get(fx, "cmd0") && json_obj_get(fx, "cmd0")->type == JSON_STRING ? json_obj_get(fx, "cmd0")->str_val : NULL) : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_run_systemctl");
    }
    return 0;
}
