/* gate: send_multiple_images */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_multi_images_core(const json_t *images, const json_t *outcomes, const json_t *anim_flags, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("send_multiple_images");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mi[4096];
        gw_multi_images_core(json_obj_get(fx, "images"), json_obj_get(fx, "outcomes"), json_obj_get(fx, "anim_flags"), mi, sizeof(mi));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", mi);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_multiple_images");
    }
    return 0;
}
