/* gate: _apply_topic_recovery */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_topic_recovery_core(int has_fn, int raises, const char *recovered, const char *orig_thread, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_apply_topic_recovery");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tr[512];
        gw_topic_recovery_core((json_obj_get(fx, "has_fn") && json_obj_get(fx, "has_fn")->type == JSON_BOOL && json_obj_get(fx, "has_fn")->bool_val ? 1 : 0), (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0), (json_obj_get(fx, "recovered") && json_obj_get(fx, "recovered")->type == JSON_STRING ? json_obj_get(fx, "recovered")->str_val : NULL), (json_obj_get(fx, "orig_thread") && json_obj_get(fx, "orig_thread")->type == JSON_STRING ? json_obj_get(fx, "orig_thread")->str_val : NULL), tr, sizeof(tr));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", tr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_topic_recovery");
    }
    return 0;
}
