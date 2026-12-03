/* gate: port__hermes_cli_heartbeat_py__format_interval — GAP sentinel for hermes_cli/heartbeat.py:format_interval */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

/* The port exists: hb_format_interval(int seconds) in src/hermes_cli/heartbeat.c.
 * This gate was a GAP sentinel. One scalar per case -> the interval table:
 *   0 -> "0d" (0 % 86400 == 0)   1 -> "1s"   3 -> "3s"   1024 -> "1024s"   -2 -> "-2s"
 */
char *hb_format_interval(int seconds);

static void trace_one(const char *input) {
    int seconds = (int)strtod(input, NULL);
    WCUP_BEGIN("format_interval");
    char *out = hb_format_interval(seconds);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("format_interval");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s format_interval <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
