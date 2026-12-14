/* gate: real__hermes_state_py___backup_content_identity
 *
 * Was a GAP SENTINEL: it returned the literal "_backup_content_identity" for every input, so the gate read as a gap
 * whatever src/ held. The port is backup_content_identity (src/persistence/sqlite/_state/hermes_state_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * backup_content_identity(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_backup_content_identity");
        char *r = backup_content_identity(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_backup_content_identity");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
