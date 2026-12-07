/* gate: _release_pending_api_work */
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
        WCUP_BEGIN("_release_pending_api_work");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            long long cnt = (long long)(json_obj_get(fx, "initial") && json_obj_get(fx, "initial")->type == JSON_NUMBER ? json_obj_get(fx, "initial")->num_val : 0.0);
            int active = (json_obj_get(fx, "active") && json_obj_get(fx, "active")->type == JSON_BOOL && json_obj_get(fx, "active")->bool_val ? 1 : 0);
            if (active && cnt > 0) cnt -= 1;
            snprintf(pack, sizeof(pack), "%lld|False", cnt);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_release_pending_api_work");
    }
    return 0;
}
