/* gate: real__gateway_run_py___goal_still_active_for_session
 *
 * Was a GAP SENTINEL: it returned the literal "_goal_still_active_for_session" for every input, so the gate read as a gap
 * whatever src/ held. The port is gw_goal_still_active_for_session (src/gateway/run_deps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool gw_goal_still_active_for_session(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_goal_still_active_for_session");
        bool r = gw_goal_still_active_for_session(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_goal_still_active_for_session");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
