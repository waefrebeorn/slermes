/* gate: _select_pool_entry */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_select_pool_entry_core(int pool_present, const json_t *selected_entry, int select_raises);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_select_pool_entry");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_select_pool_entry_core(json_obj_get(fx, "present") && json_obj_get(fx, "present")->type == JSON_BOOL && json_obj_get(fx, "present")->bool_val ? 1 : 0, json_obj_get(fx, "selected"), json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0);
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_select_pool_entry");
    }
    return 0;
}
