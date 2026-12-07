/* gate: _normalize_media_tag_path */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_normalize_tag_path_core(const char *raw, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_media_tag_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char np2[4096];
        gw_normalize_tag_path_core((json_obj_get(fx, "raw") && json_obj_get(fx, "raw")->type == JSON_STRING ? json_obj_get(fx, "raw")->str_val : NULL), np2, sizeof(np2));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", np2);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_media_tag_path");
    }
    return 0;
}
