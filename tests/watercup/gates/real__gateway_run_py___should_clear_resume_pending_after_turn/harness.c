/* gate: _should_clear_resume_pending_after_turn */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_should_clear_core(int is_dict, int interrupted, int failed, int partial, int has_error, int completed_is_false);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_should_clear_resume_pending_after_turn");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *res = fx ? json_obj_get(fx, "result") : NULL;
        json_t *comp = res && res->type == JSON_OBJECT ? json_obj_get(res, "completed") : NULL;
        int r = gw_should_clear_core(res && res->type == JSON_OBJECT ? 1 : 0,
            (res && res->type == JSON_OBJECT && json_obj_get(res, "interrupted") && json_obj_get(res, "interrupted")->type == JSON_BOOL && json_obj_get(res, "interrupted")->bool_val ? 1 : 0), (res && res->type == JSON_OBJECT && json_obj_get(res, "failed") && json_obj_get(res, "failed")->type == JSON_BOOL && json_obj_get(res, "failed")->bool_val ? 1 : 0), (res && res->type == JSON_OBJECT && json_obj_get(res, "partial") && json_obj_get(res, "partial")->type == JSON_BOOL && json_obj_get(res, "partial")->bool_val ? 1 : 0),
            res && res->type == JSON_OBJECT && json_obj_get(res, "error") && json_obj_get(res, "error")->type != JSON_NULL ? 1 : 0,
            comp && comp->type == JSON_BOOL && !comp->bool_val ? 1 : 0);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_should_clear_resume_pending_after_turn");
    }
    return 0;
}
