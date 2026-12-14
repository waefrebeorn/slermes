/* gate: real__agent_runtime_cwd_py__set_session_cwd
 *
 * Was a GAP SENTINEL: it returned the literal "set_session_cwd" for every input, so the gate read as a gap
 * whatever src/ held. The port is rcw_set_session_cwd (src/agent/runtime_cwd_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * rcw_set_session_cwd(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("set_session_cwd");
        char *r = rcw_set_session_cwd(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("set_session_cwd");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
