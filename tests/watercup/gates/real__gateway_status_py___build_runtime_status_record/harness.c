/* gate: _build_runtime_status_record */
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
        WCUP_BEGIN("_build_runtime_status_record");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            long long pid = (long long)(json_obj_get(fx, "pid") && json_obj_get(fx, "pid")->type == JSON_NUMBER ? json_obj_get(fx, "pid")->num_val : 0.0);
            const char *now = (json_obj_get(fx, "iso") && json_obj_get(fx, "iso")->type == JSON_STRING ? json_obj_get(fx, "iso")->str_val : NULL);
            const char *ts = now ? now : "";
            snprintf(pack, sizeof(pack), "%lld|starting|False|0|unknown|%s|%s|%s", pid, ts, (json_obj_get(fx, "code_sha") && json_obj_get(fx, "code_sha")->type == JSON_STRING ? json_obj_get(fx, "code_sha")->str_val : NULL) ? (json_obj_get(fx, "code_sha") && json_obj_get(fx, "code_sha")->type == JSON_STRING ? json_obj_get(fx, "code_sha")->str_val : NULL) : "None", (json_obj_get(fx, "code_version") && json_obj_get(fx, "code_version")->type == JSON_STRING ? json_obj_get(fx, "code_version")->str_val : NULL) ? (json_obj_get(fx, "code_version") && json_obj_get(fx, "code_version")->type == JSON_STRING ? json_obj_get(fx, "code_version")->str_val : NULL) : "None");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_runtime_status_record");
    }
    return 0;
}
