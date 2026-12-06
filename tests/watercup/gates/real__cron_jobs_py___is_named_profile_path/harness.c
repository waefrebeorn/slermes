/* gate: _is_named_profile_path -- pack 1/0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern int cronjobs_pure_is_named_profile_path(const char *path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_named_profile_path");
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", cronjobs_pure_is_named_profile_path(argv[i]) ? 1 : 0);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_named_profile_path");
    }
    return 0;
}
