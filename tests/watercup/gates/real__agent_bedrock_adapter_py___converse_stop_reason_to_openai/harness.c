/* gate: real__agent_bedrock_adapter_py___converse_stop_reason_to_openai
 *
 * Was a GAP SENTINEL: it returned the literal "_converse_stop_reason_to_openai" for every input, so the gate read as a gap
 * whatever src/ held. The port is brd_converse_stop_reason_to_openai (src/agent/bedrock_adapter_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * brd_converse_stop_reason_to_openai(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_converse_stop_reason_to_openai");
        char *r = brd_converse_stop_reason_to_openai(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_converse_stop_reason_to_openai");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
