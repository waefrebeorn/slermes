/* gate: real__tools_transcription_tools_py___quote_command_stt_placeholder
 *
 * Was a GAP SENTINEL: it returned the literal "_quote_command_stt_placeholder" for every input, so the gate read as a gap
 * whatever src/ held. The port is transcribe_quote_command_placeholder (src/tools/transcribe_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * transcribe_quote_command_placeholder(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_quote_command_stt_placeholder");
        char *r = transcribe_quote_command_placeholder(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_quote_command_stt_placeholder");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
