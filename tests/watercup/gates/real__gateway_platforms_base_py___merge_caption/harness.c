/* gate: _merge_caption */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_merge_caption_core(const char *existing, const char *new_text);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_merge_caption");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_merge_caption_core((json_obj_get(fx, "existing") && json_obj_get(fx, "existing")->type == JSON_STRING ? json_obj_get(fx, "existing")->str_val : NULL), (json_obj_get(fx, "new_text") && json_obj_get(fx, "new_text")->type == JSON_STRING ? json_obj_get(fx, "new_text")->str_val : NULL));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_merge_caption");
    }
    return 0;
}
