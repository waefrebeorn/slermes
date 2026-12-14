/* gate: real__agent_secret_sources_bitwarden_py___summarize_bws_stderr
 *
 * Was a GAP SENTINEL: it returned the literal "_summarize_bws_stderr" for every input, so the gate read as a gap
 * whatever src/ held. The port is bw_summarize_bws_stderr (src/agent/secret_sources/bitwarden_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bw_summarize_bws_stderr(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_summarize_bws_stderr");
        char *r = bw_summarize_bws_stderr(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_summarize_bws_stderr");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
