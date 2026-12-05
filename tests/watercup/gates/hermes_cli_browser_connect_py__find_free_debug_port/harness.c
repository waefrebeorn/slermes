/* gate: hermes_cli_browser_connect_py__find_free_debug_port
 *
 * Measures the VALUE the reference returns, not stdout. The previous harness called a print-only
 * PoP and folded the function's `int` return (always 0), so every fixture produced one cup and the
 * gate was reported PORT BLIND while the port was simply unmeasurable.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern long bcd_find_free_debug_port(long preferred, long attempts);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <arg>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_browser_connect_find_free_debug_port");
        long r = bcd_find_free_debug_port((long)strtol(argv[i], NULL, 10), 10);
        char line[4096];
        snprintf(line, sizeof line, "pref=%s;found=%ld", argv[i], r);
        WCUP_VALSTR(line);
        
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_browser_connect_find_free_debug_port");
    }
    return 0;
}
