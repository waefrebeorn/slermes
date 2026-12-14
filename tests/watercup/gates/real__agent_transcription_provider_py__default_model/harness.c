/* gate: real__agent_transcription_provider_py__default_model
 *
 * Was a GAP SENTINEL: it returned the literal "default_model" for every input, so the gate read as a gap
 * whatever src/ held. The port is cli_agent_transcription_provider_default_model (src/agent/transcription_provider.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * cli_agent_transcription_provider_default_model(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("default_model");
        const char *r = cli_agent_transcription_provider_default_model(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("default_model");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
