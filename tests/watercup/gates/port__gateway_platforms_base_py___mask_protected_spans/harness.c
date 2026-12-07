/* gate: _mask_protected_spans */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_mask_protected_core(const char *content, int inline_media_validates, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_mask_protected_spans");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mp2[16384];
        gw_mask_protected_core((json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL), (json_obj_get(fx, "inline_validates") && json_obj_get(fx, "inline_validates")->type == JSON_BOOL && json_obj_get(fx, "inline_validates")->bool_val ? 1 : 0), mp2, sizeof(mp2));
        char pack[16384];
        snprintf(pack, sizeof(pack), "%s", mp2);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_mask_protected_spans");
    }
    return 0;
}
