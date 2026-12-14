/* gate: real__tools_transcription_tools_py___get_command_stt_output_format
 *
 * Was a GAP SENTINEL: it returned the literal "_get_command_stt_output_format" for every input, so the gate read as a gap
 * whatever src/ held. The port is transcribe_get_command_stt_output_format (src/tools/transcribe_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * transcribe_get_command_stt_output_format(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_command_stt_output_format");
        const char *r = transcribe_get_command_stt_output_format(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_get_command_stt_output_format");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
