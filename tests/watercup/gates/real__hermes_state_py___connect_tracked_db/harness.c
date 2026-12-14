/* gate: real__hermes_state_py___connect_tracked_db
 *
 * Was a GAP SENTINEL: it returned the literal "_connect_tracked_db" for every input, so the gate read as a gap
 * whatever src/ held. The port is hermes_state_connect_tracked_db (src/persistence/sqlite/_state/hermes_state_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * hermes_state_connect_tracked_db(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_connect_tracked_db");
        char *r = hermes_state_connect_tracked_db(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_connect_tracked_db");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
