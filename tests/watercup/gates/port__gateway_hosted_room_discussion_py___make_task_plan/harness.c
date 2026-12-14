/* gate: port__gateway_hosted_room_discussion_py___make_task_plan
 *
 * Was a GAP SENTINEL: it returned the literal "_make_task_plan" for every input, so the gate read as a gap
 * whatever src/ held. The port is make_task_plan (src/gateway/hosted_room_discussion.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * make_task_plan(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_make_task_plan");
        char *r = make_task_plan(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_make_task_plan");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
