/* gate: real__gateway_message_timestamps_py__format_message_timestamp
 *
 * Was a GAP SENTINEL: it returned the literal "format_message_timestamp" for every input, so the gate read as a gap
 * whatever src/ held. The port is mts_format_message_timestamp (src/gateway/message_timestamps_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mts_format_message_timestamp(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_message_timestamp");
        char *r = mts_format_message_timestamp(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("format_message_timestamp");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
