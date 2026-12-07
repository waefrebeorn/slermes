/* gate: _aux_progress_active */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int aux__aux_progress_active(void);
extern void aux__notify_aux_progress(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_aux_progress_active");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int before = aux__aux_progress_active();
        char pack[64];
        snprintf(pack, sizeof(pack), "%d", before ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_aux_progress_active");
    }
    return 0;
}
