/* gate: real__agent_bedrock_adapter_py__is_anthropic_bedrock_model
 *
 * Was a GAP SENTINEL: it returned the literal "is_anthropic_bedrock_model" for every input, so the gate read as a gap
 * whatever src/ held. The port is brd_is_anthropic_bedrock_model (src/agent/bedrock_adapter_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool brd_is_anthropic_bedrock_model(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_anthropic_bedrock_model");
        bool r = brd_is_anthropic_bedrock_model(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_anthropic_bedrock_model");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
