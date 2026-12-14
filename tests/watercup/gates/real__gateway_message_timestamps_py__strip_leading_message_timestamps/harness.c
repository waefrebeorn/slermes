/* gate: real__gateway_message_timestamps_py__strip_leading_message_timestamps
 *
 * Was a GAP SENTINEL: it returned the literal "strip_leading_message_timestamps" for every input, so the gate read as a gap
 * whatever src/ held. The port is mts_strip_leading_message_timestamps (src/gateway/message_timestamps_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mts_strip_leading_message_timestamps(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("strip_leading_message_timestamps");
        char *r = mts_strip_leading_message_timestamps(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("strip_leading_message_timestamps");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
