/* gate: real__tools_cronjob_tools_py___scan_cron_prompt
 *
 * Was a GAP SENTINEL: it returned the literal "_scan_cron_prompt" for every input, so the gate read as a gap
 * whatever src/ held. The port is cron_prompt_sanitize_scan_prompt (src/tools/cron_prompt_sanitize.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cron_prompt_sanitize_scan_prompt(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_scan_cron_prompt");
        char *r = cron_prompt_sanitize_scan_prompt(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_scan_cron_prompt");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
