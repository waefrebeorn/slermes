/* gate: _canonical_skill_ref -- fixtures plain strings */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "watercup.h"
extern char *cronjobs_canonical_skill_ref(const char *raw);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_canonical_skill_ref");
        char *r = cronjobs_canonical_skill_ref(argv[i]);
        WCUP_VALSTR(r ? r : "NULL");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_canonical_skill_ref");
    }
    return 0;
}
