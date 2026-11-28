/* gate: _systemctl_cmd(system) -> list. Fixtures are JSON literals, so the twin gets a real bool. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
char *cgw_u_systemctl_cmd(const char *arg);
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gate");
        char *r = cgw_u_systemctl_cmd(argv[i]);
        WCUP_VALSTR(r ? r : "[]");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
        if (r) free(r);
    }
    return 0;
}
