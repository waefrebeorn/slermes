/* gate: _complete_relay_auxiliary_call */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_relay_complete_core(const char *outcome, const char *error_class_arg, int has_attempt, int embedded_error, const char *verdict_reason, const char *classifier_error_class);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_complete_relay_auxiliary_call");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_relay_complete_core((json_obj_get(fx, "outcome") && json_obj_get(fx, "outcome")->type == JSON_STRING ? json_obj_get(fx, "outcome")->str_val : NULL), (json_obj_get(fx, "error_class") && json_obj_get(fx, "error_class")->type == JSON_STRING ? json_obj_get(fx, "error_class")->str_val : NULL),
            (json_obj_get(fx, "has_attempt") && json_obj_get(fx, "has_attempt")->type == JSON_BOOL && json_obj_get(fx, "has_attempt")->bool_val ? 1 : 0), (json_obj_get(fx, "embedded") && json_obj_get(fx, "embedded")->type == JSON_BOOL && json_obj_get(fx, "embedded")->bool_val ? 1 : 0), (json_obj_get(fx, "verdict") && json_obj_get(fx, "verdict")->type == JSON_STRING ? json_obj_get(fx, "verdict")->str_val : NULL), (json_obj_get(fx, "classifier") && json_obj_get(fx, "classifier")->type == JSON_STRING ? json_obj_get(fx, "classifier")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_complete_relay_auxiliary_call");
    }
    return 0;
}
