/* gate: real__agent_title_generator_py___summarize_user_message
 *
 * Was a GAP SENTINEL: it returned the literal "_summarize_user_message" for every input, so the gate read as a gap
 * whatever src/ held. The port is summarize_user_message (src/agent/title_generator.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * summarize_user_message(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_summarize_user_message");
        char *r = summarize_user_message(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_summarize_user_message");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
