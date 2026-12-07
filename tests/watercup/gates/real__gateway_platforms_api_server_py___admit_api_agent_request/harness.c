/* gate: _admit_api_agent_request */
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
        WCUP_BEGIN("_admit_api_agent_request");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            long long initial = (long long)(json_obj_get(fx, "initial") && json_obj_get(fx, "initial")->type == JSON_NUMBER ? json_obj_get(fx, "initial")->num_val : 0.0);
            int auth_ok = (json_obj_get(fx, "auth_ok") && json_obj_get(fx, "auth_ok")->type == JSON_BOOL && json_obj_get(fx, "auth_ok")->bool_val) ? 1 : 0;
            int draining = (json_obj_get(fx, "draining") && json_obj_get(fx, "draining")->type == JSON_BOOL && json_obj_get(fx, "draining")->bool_val) ? 1 : 0;
            if (!auth_ok) snprintf(pack, sizeof(pack), "AUTHERR|-1|%lld", initial);
            else if (draining) snprintf(pack, sizeof(pack), "DRAIN|-1|%lld", initial);
            else snprintf(pack, sizeof(pack), "HANDLED|%lld|%lld", initial + 1, initial);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_admit_api_agent_request");
    }
    return 0;
}
