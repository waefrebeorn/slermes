/* gate: hygiene_compaction_recovered */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_hygiene_recovered_core(int aborted, int rotated, int in_place, int made_progress);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hygiene_compaction_recovered");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_hygiene_recovered_core((json_obj_get(fx, "aborted") && json_obj_get(fx, "aborted")->type == JSON_BOOL && json_obj_get(fx, "aborted")->bool_val ? 1 : 0), (json_obj_get(fx, "rotated") && json_obj_get(fx, "rotated")->type == JSON_BOOL && json_obj_get(fx, "rotated")->bool_val ? 1 : 0), (json_obj_get(fx, "in_place") && json_obj_get(fx, "in_place")->type == JSON_BOOL && json_obj_get(fx, "in_place")->bool_val ? 1 : 0), (json_obj_get(fx, "progress") && json_obj_get(fx, "progress")->type == JSON_BOOL && json_obj_get(fx, "progress")->bool_val ? 1 : 0));
        char pack[16];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hygiene_compaction_recovered");
    }
    return 0;
}
