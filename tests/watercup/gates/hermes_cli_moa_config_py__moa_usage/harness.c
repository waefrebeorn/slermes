#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
extern char *moa_usage_const(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("moa_usage");
        char *r = moa_usage_const();
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        free(r);
        WCUP_END("moa_usage");
    }
    return 0;
}
