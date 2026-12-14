/* gate: port__hermes_cli_models_py___ai_gateway_model_is_free
 *
 * Was a GAP SENTINEL: it returned the literal "_ai_gateway_model_is_free" for every input, so the gate read as a gap
 * whatever src/ held. The port is ai_gateway_model_is_free (src/hermes_cli/models_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool ai_gateway_model_is_free(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ai_gateway_model_is_free");
        bool r = ai_gateway_model_is_free(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_ai_gateway_model_is_free");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
