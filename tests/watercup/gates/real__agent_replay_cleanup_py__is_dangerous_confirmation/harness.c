/* gate: real__agent_replay_cleanup_py__is_dangerous_confirmation
 *
 * Was a GAP SENTINEL: it returned the literal "is_dangerous_confirmation" for every input, so the gate read as a gap
 * whatever src/ held. The port is agent_replay_cleanup_is_dangerous_confirmation (src/agent/replay_cleanup.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool agent_replay_cleanup_is_dangerous_confirmation(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_dangerous_confirmation");
        bool r = agent_replay_cleanup_is_dangerous_confirmation(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_dangerous_confirmation");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
