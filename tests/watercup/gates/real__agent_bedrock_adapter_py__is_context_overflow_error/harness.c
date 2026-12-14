/* gate: real__agent_bedrock_adapter_py__is_context_overflow_error
 *
 * Was a GAP SENTINEL: it returned the literal "is_context_overflow_error" for every input, so the gate read as a gap
 * whatever src/ held. The port is brd_is_context_overflow_error (src/agent/bedrock_adapter_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool brd_is_context_overflow_error(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_context_overflow_error");
        bool r = brd_is_context_overflow_error(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_context_overflow_error");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
