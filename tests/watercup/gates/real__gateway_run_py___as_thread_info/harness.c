/* gate: _as_thread_info */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_thread_info_core(const json_t *info, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_as_thread_info");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ti[512];
        gw_thread_info_core(json_obj_get(fx, "info"), ti, sizeof(ti));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", ti);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_as_thread_info");
    }
    return 0;
}
