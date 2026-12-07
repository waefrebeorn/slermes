/* gate: extract_images */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_extract_images_core(const char *content, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("extract_images");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ei[16384];
        gw_extract_images_core((json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL), ei, sizeof(ei));
        char pack[16384];
        snprintf(pack, sizeof(pack), "%s", ei);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("extract_images");
    }
    return 0;
}
