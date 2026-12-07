/* gate: _looks_like_image */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_looks_image_core(int magic_kind, int ftyp_brand_ok);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_looks_like_image");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d", gw_looks_image_core((json_obj_get(fx, "magic_kind") && json_obj_get(fx, "magic_kind")->type == JSON_NUMBER ? (int)json_obj_get(fx, "magic_kind")->num_val : 6), (json_obj_get(fx, "ftyp_ok") && json_obj_get(fx, "ftyp_ok")->type == JSON_BOOL && json_obj_get(fx, "ftyp_ok")->bool_val ? 1 : 0)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_like_image");
    }
    return 0;
}
