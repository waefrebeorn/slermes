/* gate: real__agent_tts_provider_py__resolve_output_format
 *
 * Was a GAP SENTINEL: it returned the literal "resolve_output_format" for every input, so the gate read as a gap
 * whatever src/ held. The port is ttp_resolve_output_format (src/agent/tts_provider_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ttp_resolve_output_format(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_output_format");
        char *r = ttp_resolve_output_format(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("resolve_output_format");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
