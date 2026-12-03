/* gate: part__hermes_cli_gateway_py__running
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "running" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/cli_ports.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool gwc2_running(bool service_running, const char *gateway_pids_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s running <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("running");
        int r = (int)gwc2_running((strtol(argv[i], NULL, 10) != 0), row1);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("running");
    }
    return 0;
}
