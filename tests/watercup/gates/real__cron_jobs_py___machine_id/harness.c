/* gate: _machine_id -- pack identity with pid normalized to <PID> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "watercup.h"
char *machine_id(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_machine_id");
        if (strcmp(argv[i], "-") == 0) unsetenv("HERMES_MACHINE_ID");
        else setenv("HERMES_MACHINE_ID", argv[i], 1);
        char *r = machine_id();
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", r ? r : "NULL");
        /* normalize :<pid> suffix */
        {
            char *colon = strrchr(pack, ':');
            if (colon && colon[1]) {
                int alldig = 1;
                for (char *q = colon + 1; *q; q++) if (*q < '0' || *q > '9') { alldig = 0; break; }
                if (alldig) snprintf(colon + 1, sizeof(pack) - (size_t)(colon + 1 - pack), "<PID>");
            }
        }
        /* also normalize own pid digits anywhere (hostname:pid form) */
        WCUP_VALSTR(pack);
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_machine_id");
    }
    return 0;
}
