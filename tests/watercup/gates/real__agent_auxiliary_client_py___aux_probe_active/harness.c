/* gate: _aux_probe_active */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int aux_probe_active(void);
extern int aux_probe_enter(void);
extern void aux_probe_exit(int prev);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_aux_probe_active");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int before = aux_probe_active();
        int prev_probe = aux_probe_enter();
        int inside = aux_probe_active();
        aux_probe_exit(prev_probe);
        int after = aux_probe_active();
        char pack[64];
        snprintf(pack, sizeof(pack), "%d:%d:%d", before ? 1 : 0, inside ? 1 : 0, after ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_aux_probe_active");
    }
    return 0;
}
