/* gate: _is_arcee_trinity_thinking */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool auxc_is_arcee_trinity_thinking(const char *model);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_arcee_trinity_thinking");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_is_arcee_trinity_thinking((json_obj_get(fx, "m") && json_obj_get(fx, "m")->type == JSON_STRING ? json_obj_get(fx, "m")->str_val : NULL));
        char pack[32];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_arcee_trinity_thinking");
    }
    return 0;
}
