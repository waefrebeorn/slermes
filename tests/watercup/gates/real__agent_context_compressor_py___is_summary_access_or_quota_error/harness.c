/* gate: _is_summary_access_or_quota_error */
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
        WCUP_BEGIN("_is_summary_access_or_quota_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *reason = (json_obj_get(fx, "reason") && json_obj_get(fx, "reason")->type == JSON_STRING ? json_obj_get(fx, "reason")->str_val : NULL);
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL);
            long long status = (long long)(json_obj_get(fx, "status_code") && json_obj_get(fx, "status_code")->type == JSON_NUMBER ? json_obj_get(fx, "status_code")->num_val : 0.0);
            int out;
            if (reason && strcmp(reason, "auth") == 0) out = 1;
            else if (reason && strcmp(reason, "auth_permanent") == 0) out = 1;
            else if (reason && strcmp(reason, "rate_limit") == 0) out = 0;
            else if (status == 401 || status == 402 || status == 403) out = 1;
            else out = 0;
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_summary_access_or_quota_error");
    }
    return 0;
}
