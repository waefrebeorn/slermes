/* gate: _match_extensionless_path */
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
        WCUP_BEGIN("_match_extensionless_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *safe = (json_obj_get(fx, "safe") && json_obj_get(fx, "safe")->type == JSON_STRING ? json_obj_get(fx, "safe")->str_val : NULL);
            long long eoff = (long long)(json_obj_get(fx, "end_offset") && json_obj_get(fx, "end_offset")->type == JSON_NUMBER ? json_obj_get(fx, "end_offset")->num_val : 0.0);
            if (safe) snprintf(pack, sizeof(pack), "%s|%lld", safe, eoff);
            else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_match_extensionless_path");
    }
    return 0;
}
