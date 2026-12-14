/* gate: real__utils_py__model_forces_max_completion_tokens
 *
 * Was a GAP SENTINEL: it returned the literal "model_forces_max_completion_tokens" for every input, so the gate read as a gap
 * whatever src/ held. The port is util_model_forces_max_completion_tokens (src/utils/utils.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool util_model_forces_max_completion_tokens(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("model_forces_max_completion_tokens");
        bool r = util_model_forces_max_completion_tokens(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("model_forces_max_completion_tokens");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
