/* gate: real__agent_model_metadata_py___is_custom_endpoint
 *
 * Was a GAP SENTINEL: it returned the literal "_is_custom_endpoint" for every input, so the gate read as a gap
 * whatever src/ held. The port is is_custom_endpoint (src/agent/provider_metadata.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool is_custom_endpoint(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_custom_endpoint");
        bool r = is_custom_endpoint(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_is_custom_endpoint");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
