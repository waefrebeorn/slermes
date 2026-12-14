/* gate: real__hermes_state_py___collect_delegate_child_ids
 *
 * Was a GAP SENTINEL: it returned the literal "_collect_delegate_child_ids" for every input, so the gate read as a gap
 * whatever src/ held. The port is hermes_state_collect_delegate_child_ids (src/persistence/sqlite/_state/hermes_state_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * hermes_state_collect_delegate_child_ids(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_collect_delegate_child_ids");
        char *r = hermes_state_collect_delegate_child_ids(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_collect_delegate_child_ids");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
