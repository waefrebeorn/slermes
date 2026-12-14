/* gate: port__gateway_run_py___voice_key_for_source
 *
 * Was a GAP SENTINEL: it returned the literal "_voice_key_for_source" for every input, so the gate read as a gap
 * whatever src/ held. The port is voice_key_for_source (src/gateway/run_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * voice_key_for_source(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_voice_key_for_source");
        char *r = voice_key_for_source(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_voice_key_for_source");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
