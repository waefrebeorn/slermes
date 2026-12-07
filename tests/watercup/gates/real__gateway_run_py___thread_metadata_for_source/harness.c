/* gate: _thread_metadata_for_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_thread_metadata_source_core(const json_t *target_meta, int is_slack, const char *scope_id, const char *user_id, const char *profile);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_thread_metadata_for_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_thread_metadata_source_core(json_obj_get(fx, "target_meta"),
            json_obj_get(fx, "is_slack") && json_obj_get(fx, "is_slack")->type == JSON_BOOL && json_obj_get(fx, "is_slack")->bool_val ? 1 : 0,
            (json_obj_get(fx, "scope_id") && json_obj_get(fx, "scope_id")->type == JSON_STRING ? json_obj_get(fx, "scope_id")->str_val : NULL), (json_obj_get(fx, "user_id") && json_obj_get(fx, "user_id")->type == JSON_STRING ? json_obj_get(fx, "user_id")->str_val : NULL), (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_thread_metadata_for_source");
    }
    return 0;
}
