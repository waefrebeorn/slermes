/* gate: _seed_hygiene_system_prompt */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_seed_hygiene_core(int row_present, const char *prompt, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_seed_hygiene_system_prompt");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sh[4096];
        json_t *rv = fx ? json_obj_get(fx, "row") : NULL;
        gw_seed_hygiene_core(rv && rv->type == JSON_OBJECT ? 1 : 0,
            rv && rv->type == JSON_OBJECT ? (json_obj_get(rv, "system_prompt") && json_obj_get(rv, "system_prompt")->type == JSON_STRING ? json_obj_get(rv, "system_prompt")->str_val : NULL) : NULL,
            sh, sizeof(sh));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", sh);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_seed_hygiene_system_prompt");
    }
    return 0;
}
