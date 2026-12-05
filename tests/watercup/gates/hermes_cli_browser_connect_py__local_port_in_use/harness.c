/* gate: hermes_cli_browser_connect_py__local_port_in_use
 *
 * Measures the VALUE the reference returns, not stdout. The previous harness called a print-only
 * PoP and folded the function's `int` return (always 0), so every fixture produced one cup and the
 * gate was reported PORT BLIND while the port was simply unmeasurable.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int bcd_local_port_in_use(long port, double timeout_s);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <arg>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_browser_connect_local_port_in_use");
        int r = bcd_local_port_in_use((long)strtol(argv[i], NULL, 10), 0.5);
        char line[4096];
        snprintf(line, sizeof line, "p=%s;in_use=%d", argv[i], r);
        WCUP_VALSTR(line);
        
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_browser_connect_local_port_in_use");
    }
    return 0;
}
