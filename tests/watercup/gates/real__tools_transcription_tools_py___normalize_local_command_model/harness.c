/* gate: real__tools_transcription_tools_py___normalize_local_command_model
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_local_command_model" for every input, so the gate read as a gap
 * whatever src/ held. The port is tsc_normalize_local_command_model (src/tools/transcription_wrappers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * tsc_normalize_local_command_model(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_local_command_model");
        const char *r = tsc_normalize_local_command_model(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_local_command_model");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
