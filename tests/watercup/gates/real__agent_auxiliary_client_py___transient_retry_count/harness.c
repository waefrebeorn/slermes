/* gate: _transient_retry_count */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_transient_retry_count_core(const json_t *cfg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_transient_retry_count");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_transient_retry_count_core(fx);
        char pack[64];
        snprintf(pack, sizeof(pack), "%d", r);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_transient_retry_count");
    }
    return 0;
}
