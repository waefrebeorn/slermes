/* gate: _is_queue_text_debounce_candidate */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_debounce_candidate_core(const char *mode, int is_text, int internal, int is_command, const char *text);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_queue_text_debounce_candidate");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d", gw_debounce_candidate_core((json_obj_get(fx, "mode") && json_obj_get(fx, "mode")->type == JSON_STRING ? json_obj_get(fx, "mode")->str_val : NULL), (json_obj_get(fx, "is_text") && json_obj_get(fx, "is_text")->type == JSON_BOOL && json_obj_get(fx, "is_text")->bool_val ? 1 : 0), (json_obj_get(fx, "internal") && json_obj_get(fx, "internal")->type == JSON_BOOL && json_obj_get(fx, "internal")->bool_val ? 1 : 0), (json_obj_get(fx, "is_command") && json_obj_get(fx, "is_command")->type == JSON_BOOL && json_obj_get(fx, "is_command")->bool_val ? 1 : 0), (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_queue_text_debounce_candidate");
    }
    return 0;
}
