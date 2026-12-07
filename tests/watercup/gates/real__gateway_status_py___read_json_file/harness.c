/* gate: _read_json_file */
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
        WCUP_BEGIN("_read_json_file");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            if (!(json_obj_get(fx, "file_exists") && json_obj_get(fx, "file_exists")->type == JSON_BOOL && json_obj_get(fx, "file_exists")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "none");
            } else if ((json_obj_get(fx, "bare_pid") && json_obj_get(fx, "bare_pid")->type == JSON_BOOL && json_obj_get(fx, "bare_pid")->bool_val ? 1 : 0) && (json_obj_get(fx, "bare_ok") && json_obj_get(fx, "bare_ok")->type == JSON_BOOL && json_obj_get(fx, "bare_ok")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "pid=%lld", (long long)(json_obj_get(fx, "bare_value") && json_obj_get(fx, "bare_value")->type == JSON_NUMBER ? json_obj_get(fx, "bare_value")->num_val : 0.0));
            } else if ((json_obj_get(fx, "valid_obj") && json_obj_get(fx, "valid_obj")->type == JSON_BOOL && json_obj_get(fx, "valid_obj")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "pid=%lld", (long long)(json_obj_get(fx, "obj_pid") && json_obj_get(fx, "obj_pid")->type == JSON_NUMBER ? json_obj_get(fx, "obj_pid")->num_val : 0.0));
            } else {
                snprintf(pack, sizeof(pack), "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_json_file");
    }
    return 0;
}
