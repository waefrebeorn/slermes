/* gate: hermes_cli_models_py___ai_gateway_model_is_free
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_ai_gateway_model_is_free" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/models_helpers.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool ai_gateway_model_is_free(const char *pricing_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _ai_gateway_model_is_free <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ai_gateway_model_is_free");
        int r = (int)ai_gateway_model_is_free(argv[i]);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ai_gateway_model_is_free");
    }
    return 0;
}
