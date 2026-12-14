/* gate: real__agent_usage_pricing_py___normalize_bedrock_model_name
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_bedrock_model_name" for every input, so the gate read as a gap
 * whatever src/ held. The port is upr_normalize_bedrock_model_name (src/agent/usage_pricing_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * upr_normalize_bedrock_model_name(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_bedrock_model_name");
        char *r = upr_normalize_bedrock_model_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_bedrock_model_name");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
