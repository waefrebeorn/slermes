/* gate: real__agent_transcription_provider_py__list_models
 *
 * Was a GAP SENTINEL: it returned the literal "list_models" for every input, so the gate read as a gap
 * whatever src/ held. The port is cli_agent_transcription_provider_list_models (src/agent/transcription_provider.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cli_agent_transcription_provider_list_models(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("list_models");
        char *r = cli_agent_transcription_provider_list_models(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("list_models");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
