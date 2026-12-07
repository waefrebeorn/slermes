/* gate: _can_merge_text_debounce_events */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_can_merge_core(int same_burst, int reply_conflict);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_can_merge_text_debounce_events");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_can_merge_core((json_obj_get(fx, "same_burst") && json_obj_get(fx, "same_burst")->type == JSON_BOOL && json_obj_get(fx, "same_burst")->bool_val ? 1 : 0), (json_obj_get(fx, "conflict") && json_obj_get(fx, "conflict")->type == JSON_BOOL && json_obj_get(fx, "conflict")->bool_val ? 1 : 0));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_can_merge_text_debounce_events");
    }
    return 0;
}
