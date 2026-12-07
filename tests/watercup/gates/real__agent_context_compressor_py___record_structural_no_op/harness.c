/* gate: _record_structural_no_op */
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
        WCUP_BEGIN("_record_structural_no_op");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            double now = (json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0);
            double backoff = (json_obj_get(fx, "backoff_seconds") && json_obj_get(fx, "backoff_seconds")->type == JSON_NUMBER ? json_obj_get(fx, "backoff_seconds")->num_val : 0.0);
            long long nmsg = (long long)(json_obj_get(fx, "n_messages") && json_obj_get(fx, "n_messages")->type == JSON_NUMBER ? json_obj_get(fx, "n_messages")->num_val : 0.0);
            snprintf(pack, sizeof(pack), "%g|%lld", now + backoff, nmsg);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_record_structural_no_op");
    }
    return 0;
}
