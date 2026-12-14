/* gate: real__agent_moa_trace_py___sanitize_session_id
 *
 * Was a GAP SENTINEL: it returned the literal "_sanitize_session_id" for every input, so the gate read as a gap
 * whatever src/ held. The port is moa_trace_sanitize_session_id (src/agent/moa_trace_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * moa_trace_sanitize_session_id(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sanitize_session_id");
        char *r = moa_trace_sanitize_session_id(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_sanitize_session_id");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
