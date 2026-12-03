/* gate: port__hermes_cli_status_py__check_mark — GAP sentinel for check_mark */
/* The port exists: hermes_cli_status_check_mark(int ok) in
 * src/hermes_cli/status_helpers.c. This gate was a GAP sentinel.
 * ok is truthiness in Python: 0 -> "✗", anything else -> "✓". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

char *hermes_cli_status_check_mark(int ok);

static void trace_one(const char *input) {
    int ok = (int)strtod(input, NULL);
    WCUP_BEGIN("check_mark");
    char *out = hermes_cli_status_check_mark(ok);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("check_mark");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s check_mark <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
