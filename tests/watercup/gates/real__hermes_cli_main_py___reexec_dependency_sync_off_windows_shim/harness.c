/* gate: real__hermes_cli_main_py___reexec_dependency_sync_off_windows_shim
 *
 * Was a GAP SENTINEL: it returned the literal "_reexec_dependency_sync_off_windows_shim" for every input, so the gate read as a gap
 * whatever src/ held. The port is mn_reexec_dependency_sync_off_windows_shim (src/hermes_cli/main_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool mn_reexec_dependency_sync_off_windows_shim(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reexec_dependency_sync_off_windows_shim");
        bool r = mn_reexec_dependency_sync_off_windows_shim(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_reexec_dependency_sync_off_windows_shim");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
