/* gate: real__hermes_cli__scan_venv_blockers_py___redact_sensitive_cmdline
 *
 * Was a GAP SENTINEL: it returned the literal "_redact_sensitive_cmdline" for every input, so the gate read as a gap
 * whatever src/ held. The port is scanvb_redact_sensitive_cmdline (src/hermes_cli/scan_venv_blockers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * scanvb_redact_sensitive_cmdline(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redact_sensitive_cmdline");
        char *r = scanvb_redact_sensitive_cmdline(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_redact_sensitive_cmdline");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
