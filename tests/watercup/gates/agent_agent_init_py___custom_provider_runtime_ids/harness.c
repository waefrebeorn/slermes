/* gate: _custom_provider_runtime_ids(value) -> set of identities, as a sorted JSON array. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
char *agent_agent_init_u_custom_provider_runtime_ids(const char *value);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gate");
        char *r = agent_agent_init_u_custom_provider_runtime_ids(argv[i]);
        WCUP_VALSTR(r ? r : "[]");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
        if (r) free(r);
    }
    return 0;
}
