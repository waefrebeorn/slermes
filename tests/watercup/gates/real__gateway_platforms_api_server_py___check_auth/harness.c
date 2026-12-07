/* gate: _check_auth */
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
        WCUP_BEGIN("_check_auth");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *ek = json_obj_get(fx, "expected_key");
            int has_key = ek && ek->type == JSON_STRING && *ek->str_val;
            int prof_nd = (json_obj_get(fx, "profile_nondefault") && json_obj_get(fx, "profile_nondefault")->type == JSON_BOOL && json_obj_get(fx, "profile_nondefault")->bool_val) ? 1 : 0;
            int ok;
            if (!has_key) {
                ok = !prof_nd;
            } else {
                json_t *ah = json_obj_get(fx, "auth_header");
                int bearer = ah && ah->type == JSON_STRING && strncmp(ah->str_val, "Bearer ", 7) == 0;
                int match = (json_obj_get(fx, "token_matches") && json_obj_get(fx, "token_matches")->type == JSON_BOOL && json_obj_get(fx, "token_matches")->bool_val) ? 1 : 0;
                ok = bearer && match;
            }
            snprintf(pack, sizeof(pack), "%s", ok ? "ok" : "fail");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_check_auth");
    }
    return 0;
}
