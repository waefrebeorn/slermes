/* gate: real__hermes_state_py__iter_deleted_sqlite_sidecar_holders
 *
 * Was a GAP SENTINEL: it returned the literal "iter_deleted_sqlite_sidecar_holders" for every input, so the gate read as a gap
 * whatever src/ held. The port is iter_deleted_sqlite_sidecar_holders (src/persistence/sqlite/_state/hermes_state_db_identity.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * iter_deleted_sqlite_sidecar_holders(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("iter_deleted_sqlite_sidecar_holders");
        char *r = iter_deleted_sqlite_sidecar_holders(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("iter_deleted_sqlite_sidecar_holders");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
