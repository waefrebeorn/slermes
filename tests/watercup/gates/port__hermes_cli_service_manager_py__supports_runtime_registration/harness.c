/* gate: port__hermes_cli_service_manager_py__supports_runtime_registration */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int sm_supports_runtime_registration(const char *kind);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <kind>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("sm_supports_runtime_registration");
        /* Python: a method on the manager class. S6 -> True, every other
         * manager -> False. The fixture is the detected kind. */
        int result = sm_supports_runtime_registration(argv[i]);
        WCUP_VALINT(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("sm_supports_runtime_registration");
    }
    return 0;
}
