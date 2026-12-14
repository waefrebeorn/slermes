/* gate: real__agent_secret_sources_command_py__parse_secret_output
 *
 * Was a GAP SENTINEL: it returned the literal "parse_secret_output" for every input, so the gate read as a gap
 * whatever src/ held. The port is cmd_parse_secret_output (src/agent/secret_sources/secret_sources_command_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cmd_parse_secret_output(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("parse_secret_output");
        char *r = cmd_parse_secret_output(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("parse_secret_output");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
