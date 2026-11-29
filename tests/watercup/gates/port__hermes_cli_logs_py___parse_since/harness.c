/* gate: port__hermes_cli_logs_py___parse_since -- measures the PURE half of _parse_since.
 *
 * Python returns datetime.now() - timedelta(...), so the timestamp itself cannot be compared; what can differ is
 * whether a string parses and to how many seconds. cli_logs_since_seconds returns that, or -1. The clock
 * subtraction stays in cli_logs_parse_since, which calls it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern long cli_logs_since_seconds(const char *since_str);

static void trace_one(const char *input) {
    WCUP_BEGIN("_parse_since");
    long seconds = cli_logs_since_seconds(input);
    char buf[32];
    snprintf(buf, sizeof buf, "%ld", seconds);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_parse_since");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _parse_since <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
