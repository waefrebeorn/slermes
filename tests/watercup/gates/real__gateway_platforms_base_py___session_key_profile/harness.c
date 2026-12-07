/* gate: _session_key_profile */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_session_key_profile_core(int identity_present, const char *identity_profile, const char *source_profile, const char *owner_profile, int store_has_resolver, const char *resolver_result);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_session_key_profile");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_session_key_profile_core((json_obj_get(fx, "identity_present") && json_obj_get(fx, "identity_present")->type == JSON_BOOL && json_obj_get(fx, "identity_present")->bool_val ? 1 : 0), (json_obj_get(fx, "identity_profile") && json_obj_get(fx, "identity_profile")->type == JSON_STRING ? json_obj_get(fx, "identity_profile")->str_val : NULL), (json_obj_get(fx, "source_profile") && json_obj_get(fx, "source_profile")->type == JSON_STRING ? json_obj_get(fx, "source_profile")->str_val : NULL), (json_obj_get(fx, "owner_profile") && json_obj_get(fx, "owner_profile")->type == JSON_STRING ? json_obj_get(fx, "owner_profile")->str_val : NULL), (json_obj_get(fx, "store_has_resolver") && json_obj_get(fx, "store_has_resolver")->type == JSON_BOOL && json_obj_get(fx, "store_has_resolver")->bool_val ? 1 : 0), (json_obj_get(fx, "resolver_result") && json_obj_get(fx, "resolver_result")->type == JSON_STRING ? json_obj_get(fx, "resolver_result")->str_val : NULL));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "none");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_key_profile");
    }
    return 0;
}
