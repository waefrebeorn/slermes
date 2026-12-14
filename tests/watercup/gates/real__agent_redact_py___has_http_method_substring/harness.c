/* gate: real__agent_redact_py___has_http_method_substring
 *
 * Was a GAP SENTINEL: it returned the literal "_has_http_method_substring" for every input, so the gate read as a gap
 * whatever src/ held. The port is red_has_http_method_substring (src/agent/redact_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool red_has_http_method_substring(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_has_http_method_substring");
        bool r = red_has_http_method_substring(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_has_http_method_substring");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
