/* gate: real__hermes_cli_config_py___looks_structured_value
 *
 * Was a GAP SENTINEL: it returned the literal "_looks_structured_value" for every input, so the gate read as a gap
 * whatever src/ held. The port is config_py_looks_structured_value (src/hermes_cli/config_py_pure.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool config_py_looks_structured_value(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_looks_structured_value");
        bool r = config_py_looks_structured_value(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_looks_structured_value");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
