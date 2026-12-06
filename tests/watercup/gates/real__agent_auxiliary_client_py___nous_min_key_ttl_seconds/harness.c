/* gate: _nous_min_key_ttl_seconds -- fixtures env values ("" = unset) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern long auxc_nous_min_key_ttl_seconds(const char *env_val);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_nous_min_key_ttl_seconds");
        long r = auxc_nous_min_key_ttl_seconds(argv[i][0] == '\0' ? NULL : argv[i]);
        char pack[64];
        snprintf(pack, sizeof(pack), "%ld", r);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_nous_min_key_ttl_seconds");
    }
    return 0;
}
