/* gate: real__agent_transports_types_py__anthropic_content_blocks
 *
 * Was a GAP SENTINEL: it returned the literal "anthropic_content_blocks" for every input, so the gate read as a gap
 * whatever src/ held. The port is tpt_anthropic_content_blocks (src/agent/transports/transports_types_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * tpt_anthropic_content_blocks(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("anthropic_content_blocks");
        char *r = tpt_anthropic_content_blocks(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("anthropic_content_blocks");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
