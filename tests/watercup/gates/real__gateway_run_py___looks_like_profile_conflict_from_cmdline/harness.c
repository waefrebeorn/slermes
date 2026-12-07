/* gate: _looks_like_profile_conflict_from_cmdline */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_profile_conflict_core(const char *profile_name, int profile_is_none, const json_t *tokens, const char *our_home);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_looks_like_profile_conflict_from_cmdline");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_profile_conflict_core((json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL), (json_obj_get(fx, "profile_none") && json_obj_get(fx, "profile_none")->type == JSON_BOOL && json_obj_get(fx, "profile_none")->bool_val ? 1 : 0), json_obj_get(fx, "tokens"), (json_obj_get(fx, "our_home") && json_obj_get(fx, "our_home")->type == JSON_STRING ? json_obj_get(fx, "our_home")->str_val : NULL));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_like_profile_conflict_from_cmdline");
    }
    return 0;
}
