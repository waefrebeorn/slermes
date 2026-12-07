/* gate: _session_key_for_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_session_key_core(int store_present, int store_raises, int store_key_nonempty, int identity_present, const char *identity_profile, int multiplex, const char *source_profile, int active_raises, const char *active_name, const char *fallback_key);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_session_key_for_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_session_key_core((json_obj_get(fx, "store_present") && json_obj_get(fx, "store_present")->type == JSON_BOOL && json_obj_get(fx, "store_present")->bool_val ? 1 : 0), (json_obj_get(fx, "store_raises") && json_obj_get(fx, "store_raises")->type == JSON_BOOL && json_obj_get(fx, "store_raises")->bool_val ? 1 : 0), (json_obj_get(fx, "store_key") && json_obj_get(fx, "store_key")->type == JSON_BOOL && json_obj_get(fx, "store_key")->bool_val ? 1 : 0), (json_obj_get(fx, "identity_present") && json_obj_get(fx, "identity_present")->type == JSON_BOOL && json_obj_get(fx, "identity_present")->bool_val ? 1 : 0), (json_obj_get(fx, "identity_profile") && json_obj_get(fx, "identity_profile")->type == JSON_STRING ? json_obj_get(fx, "identity_profile")->str_val : NULL), (json_obj_get(fx, "multiplex") && json_obj_get(fx, "multiplex")->type == JSON_BOOL && json_obj_get(fx, "multiplex")->bool_val ? 1 : 0), (json_obj_get(fx, "source_profile") && json_obj_get(fx, "source_profile")->type == JSON_STRING ? json_obj_get(fx, "source_profile")->str_val : NULL), (json_obj_get(fx, "active_raises") && json_obj_get(fx, "active_raises")->type == JSON_BOOL && json_obj_get(fx, "active_raises")->bool_val ? 1 : 0), (json_obj_get(fx, "active_name") && json_obj_get(fx, "active_name")->type == JSON_STRING ? json_obj_get(fx, "active_name")->str_val : NULL), (json_obj_get(fx, "fallback_key") && json_obj_get(fx, "fallback_key")->type == JSON_STRING ? json_obj_get(fx, "fallback_key")->str_val : NULL));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_key_for_source");
    }
    return 0;
}
