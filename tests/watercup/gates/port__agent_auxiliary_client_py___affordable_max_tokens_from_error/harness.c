/* gate: port__agent_auxiliary_client_py___affordable_max_tokens_from_error
 *
 * WIRED TO THE PORT. The harness returned the function name for every input; the port
 * (src/agent/auxiliary_client_gaps.c:affordable_max_tokens_from_error) reads the count out of
 * the provider sentence, subtracts the 64-token margin and calls anything under 512 exhausted.
 * Python answers None in that case, which the C side carries as 0.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int affordable_max_tokens_from_error(const char *error);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _affordable_max_tokens_from_error <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char buf[32];
        int r = affordable_max_tokens_from_error(argv[i]);
        WCUP_BEGIN("_affordable_max_tokens_from_error");
        if (r > 0) snprintf(buf, sizeof buf, "%d", r); else buf[0] = 0;
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_affordable_max_tokens_from_error");
    }
    return 0;
}
