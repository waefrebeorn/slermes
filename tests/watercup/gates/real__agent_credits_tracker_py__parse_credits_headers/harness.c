/* gate: real__agent_credits_tracker_py__parse_credits_headers
 *
 * Was a GAP SENTINEL: it returned the literal "parse_credits_headers" for every input, so the gate read as a gap
 * whatever src/ held. The port is crt_parse_credits_headers (src/agent/credits_tracker_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * crt_parse_credits_headers(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("parse_credits_headers");
        char *r = crt_parse_credits_headers(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("parse_credits_headers");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
