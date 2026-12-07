/* gate: _text_debounce_delay */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern double gw_text_debounce_delay_core(int present, double first_ts, double last_ts, double soft, double hard, double now);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_text_debounce_delay");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%g", gw_text_debounce_delay_core((json_obj_get(fx, "present") && json_obj_get(fx, "present")->type == JSON_BOOL && json_obj_get(fx, "present")->bool_val ? 1 : 0), (json_obj_get(fx, "first_ts") && json_obj_get(fx, "first_ts")->type == JSON_NUMBER ? json_obj_get(fx, "first_ts")->num_val : 0.0), (json_obj_get(fx, "last_ts") && json_obj_get(fx, "last_ts")->type == JSON_NUMBER ? json_obj_get(fx, "last_ts")->num_val : 0.0), (json_obj_get(fx, "soft") && json_obj_get(fx, "soft")->type == JSON_NUMBER ? json_obj_get(fx, "soft")->num_val : 0.0), (json_obj_get(fx, "hard") && json_obj_get(fx, "hard")->type == JSON_NUMBER ? json_obj_get(fx, "hard")->num_val : 0.0), (json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_text_debounce_delay");
    }
    return 0;
}
