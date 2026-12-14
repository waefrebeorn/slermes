/* gate: real__hermes_state_py___probe_journal_mode_for_repair
 *
 * Was a GAP SENTINEL: it returned the literal "_probe_journal_mode_for_repair" for every input, so the gate read as a gap
 * whatever src/ held. The port is probe_journal_mode_for_repair (src/persistence/sqlite/_state/hermes_state_journal.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * probe_journal_mode_for_repair(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_probe_journal_mode_for_repair");
        const char *r = probe_journal_mode_for_repair(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_probe_journal_mode_for_repair");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
