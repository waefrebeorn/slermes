/* gate: hermes_cli_config_py___looks_structured_value
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_looks_structured_value" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/config_py_pure.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool config_py_looks_structured_value(const char *value);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _looks_structured_value <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_looks_structured_value");
        int r = (int)config_py_looks_structured_value(a0);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_structured_value");
    }
    return 0;
}
