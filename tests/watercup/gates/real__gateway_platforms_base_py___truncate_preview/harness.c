/* gate: _truncate_preview */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_truncate_preview_core(const char *text, long long budget, const char *suffix, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_truncate_preview");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tp2[8192];
        gw_truncate_preview_core((json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), (long long)(json_obj_get(fx, "budget") && json_obj_get(fx, "budget")->type == JSON_NUMBER ? json_obj_get(fx, "budget")->num_val : 0.0), (json_obj_get(fx, "suffix") && json_obj_get(fx, "suffix")->type == JSON_STRING ? json_obj_get(fx, "suffix")->str_val : NULL), tp2, sizeof(tp2));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", tp2);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_truncate_preview");
    }
    return 0;
}
