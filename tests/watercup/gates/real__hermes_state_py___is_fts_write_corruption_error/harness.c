/* gate: real__hermes_state_py___is_fts_write_corruption_error
 *
 * Was a GAP SENTINEL: it returned the literal "_is_fts_write_corruption_error" for every input, so the gate read as a gap
 * whatever src/ held. The port is hermes_state_is_fts_write_corruption_error (src/persistence/sqlite/_state/hermes_state_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool hermes_state_is_fts_write_corruption_error(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_fts_write_corruption_error");
        bool r = hermes_state_is_fts_write_corruption_error(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_is_fts_write_corruption_error");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
