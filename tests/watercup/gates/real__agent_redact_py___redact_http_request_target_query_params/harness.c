/* gate: real__agent_redact_py___redact_http_request_target_query_params
 *
 * Was a GAP SENTINEL: it returned the literal "_redact_http_request_target_query_params" for every input, so the gate read as a gap
 * whatever src/ held. The port is red_redact_http_request_target_query_params (src/agent/redact_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * red_redact_http_request_target_query_params(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redact_http_request_target_query_params");
        char *r = red_redact_http_request_target_query_params(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_redact_http_request_target_query_params");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
