/* gate: _validate_base_url -- pack ok/raise */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern int auxc_validate_base_url(const char *base_url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_validate_base_url");
        int r = auxc_validate_base_url(argv[i]);
        WCUP_VALSTR(r == 0 ? "ok" : "raise");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_validate_base_url");
    }
    return 0;
}
