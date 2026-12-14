/* gate: port__hermes_cli_logs_py___extract_logger_name
 *
 * Was a GAP SENTINEL: it returned the literal "_extract_logger_name" for every input, so the gate read as a gap
 * whatever src/ held. The port is cli_logs_extract_logger_name (src/hermes_cli/logs.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cli_logs_extract_logger_name(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_logger_name");
        char *r = cli_logs_extract_logger_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_extract_logger_name");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
