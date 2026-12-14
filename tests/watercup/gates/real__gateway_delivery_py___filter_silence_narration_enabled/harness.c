/* gate: real__gateway_delivery_py___filter_silence_narration_enabled
 *
 * Was a GAP SENTINEL: it returned the literal "_filter_silence_narration_enabled" for every input, so the gate read as a gap
 * whatever src/ held. The port is filter_silence_narration_enabled (src/gateway/delivery.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool filter_silence_narration_enabled(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_filter_silence_narration_enabled");
        bool r = filter_silence_narration_enabled(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_filter_silence_narration_enabled");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
