/* gate: _resolve_profile_home_for_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_config_home_core(int has_override, const char *override_str, const char *home_str, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_profile_home_for_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rh[1024];
        gw_config_home_core(1, (json_obj_get(fx, "resolved") && json_obj_get(fx, "resolved")->type == JSON_STRING ? json_obj_get(fx, "resolved")->str_val : NULL), "", rh, sizeof(rh));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rh);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_profile_home_for_source");
    }
    return 0;
}
