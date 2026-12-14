/* gate: real__hermes_state_py___live_writer_holds_db
 *
 * Was a GAP SENTINEL: it returned the literal "_live_writer_holds_db" for every input, so the gate read as a gap
 * whatever src/ held. The port is live_writer_holds_db (src/persistence/sqlite/_state/hermes_state_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool live_writer_holds_db(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_live_writer_holds_db");
        bool r = live_writer_holds_db(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_live_writer_holds_db");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
