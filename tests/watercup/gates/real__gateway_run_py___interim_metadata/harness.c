/* gate: _interim_metadata */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_interim_core(const json_t *metadata, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_interim_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char im[4096];
        gw_interim_core(json_obj_get(fx, "metadata"), im, sizeof(im));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", im);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_interim_metadata");
    }
    return 0;
}
