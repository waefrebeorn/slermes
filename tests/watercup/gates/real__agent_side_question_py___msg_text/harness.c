/* gate: real__agent_side_question_py___msg_text
 *
 * Was a GAP SENTINEL: it returned the literal "_msg_text" for every input, so the gate read as a gap
 * whatever src/ held. The port is bg_review_msg_text (src/agent/background_review.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bg_review_msg_text(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_msg_text");
        char *r = bg_review_msg_text(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_msg_text");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
