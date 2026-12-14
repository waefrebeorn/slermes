/* gate: real__gateway_message_timestamps_py___parse_timestamp_prefix
 *
 * Was a GAP SENTINEL: it returned the literal "_parse_timestamp_prefix" for every input, so the gate read as a gap
 * whatever src/ held. The port is mts_parse_timestamp_prefix (src/gateway/message_timestamps_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mts_parse_timestamp_prefix(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_timestamp_prefix");
        char *r = mts_parse_timestamp_prefix(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_parse_timestamp_prefix");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
