/* gate: real__agent_gemini_native_adapter_py__translate_stream_event
 *
 * Was a GAP SENTINEL: it returned the literal "translate_stream_event" for every input, so the gate read as a gap
 * whatever src/ held. The port is gna_translate_stream_event (src/agent/gemini_native_adapter_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * gna_translate_stream_event(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("translate_stream_event");
        char *r = gna_translate_stream_event(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("translate_stream_event");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
