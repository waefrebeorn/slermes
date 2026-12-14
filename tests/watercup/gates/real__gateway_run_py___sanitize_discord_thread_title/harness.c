/* gate: real__gateway_run_py___sanitize_discord_thread_title
 *
 * Was a GAP SENTINEL: it returned the literal "_sanitize_discord_thread_title" for every input, so the gate read as a gap
 * whatever src/ held. The port is w6_runtopics_d5aa88_sanitize_discord_thread_title (src/gateway/run_topics.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * w6_runtopics_d5aa88_sanitize_discord_thread_title(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sanitize_discord_thread_title");
        char *r = w6_runtopics_d5aa88_sanitize_discord_thread_title(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_sanitize_discord_thread_title");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
