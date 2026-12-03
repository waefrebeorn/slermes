/* gate: port__hermes_cli_banner_py___format_update_notice — GAP sentinel for hermes_cli/banner.py:_format_update_notice */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

/* The port exists: banner_format_update_notice(int behind) in
 * src/hermes_cli/banner_pure.c. This gate was a GAP sentinel echoing the name.
 * One scalar per case drives `behind`; the twin does the same int() conversion the
 * C parameter implies, so both sides answer on the integer domain the API takes. */
char *banner_format_update_notice(int behind);

static void trace_one(const char *input) {
    int behind = (int)strtod(input, NULL);
    WCUP_BEGIN("_format_update_notice");
    char *out = banner_format_update_notice(behind);
    WCUP_VALSTR(out ? out : "(null)");
    free(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_format_update_notice");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _format_update_notice <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
