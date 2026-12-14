/* gate: port__hermes_cli_kanban_db_py___nearest_existing_path
 *
 * Was a GAP SENTINEL: it returned the literal "_nearest_existing_path" for every input, so the gate read as a gap
 * whatever src/ held. The port is kdb_nearest_existing_path (src/hermes_cli/kanban_db_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * kdb_nearest_existing_path(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_nearest_existing_path");
        char *r = kdb_nearest_existing_path(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_nearest_existing_path");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
