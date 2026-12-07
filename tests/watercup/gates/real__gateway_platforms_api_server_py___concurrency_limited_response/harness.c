/* gate: _concurrency_limited_response */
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
        WCUP_BEGIN("_concurrency_limited_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            long long limit = (long long)(json_obj_get(fx, "limit") && json_obj_get(fx, "limit")->type == JSON_NUMBER ? json_obj_get(fx, "limit")->num_val : 0.0);
            long long inflight = (long long)(json_obj_get(fx, "inflight") && json_obj_get(fx, "inflight")->type == JSON_NUMBER ? json_obj_get(fx, "inflight")->num_val : 0.0);
            if ((json_obj_get(fx, "reservation_active") && json_obj_get(fx, "reservation_active")->type == JSON_BOOL && json_obj_get(fx, "reservation_active")->bool_val ? 1 : 0)) inflight -= 1;
            if (limit <= 0 || inflight < limit) snprintf(pack, sizeof(pack), "none");
            else snprintf(pack, sizeof(pack), "Too many concurrent runs (max %lld)|429|rate_limit_exceeded|Retry-After=1", limit);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_concurrency_limited_response");
    }
    return 0;
}
