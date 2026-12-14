/* gate: real__hermes_cli_pty_session_py__snapshot
 *
 * Was a GAP SENTINEL: it returned the literal "snapshot" for every input, so the gate read as a gap
 * whatever src/ held. The port is pty_snapshot (src/hermes_cli/pty_session_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * pty_snapshot(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("snapshot");
        char *r = pty_snapshot(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("snapshot");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
