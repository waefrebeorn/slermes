/* gate: _resolve_context_length */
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
        WCUP_BEGIN("_resolve_context_length");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *cached = json_obj_get(fx, "cached");
            if (cached && cached->type == JSON_NUMBER) snprintf(pack, sizeof(pack), "%lld", (long long)cached->num_val);
            else snprintf(pack, sizeof(pack), "%lld", (long long)(json_obj_get(fx, "resolved") && json_obj_get(fx, "resolved")->type == JSON_NUMBER ? json_obj_get(fx, "resolved")->num_val : 0.0));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_context_length");
    }
    return 0;
}
