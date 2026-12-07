/* gate: _shutdown_executor alive-after-drain count (drain=0 fixtures) */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_shutdown_count_core(const json_t *workers, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_shutdown_executor");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sc[64];
        gw_shutdown_count_core(json_obj_get(fx, "workers"), sc, sizeof(sc));
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", sc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_shutdown_executor");
    }
    return 0;
}
