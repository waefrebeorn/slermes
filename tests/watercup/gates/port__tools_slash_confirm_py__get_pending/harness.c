/* gate: port__tools_slash_confirm_py__get_pending
 *
 * Was a GAP SENTINEL: it returned the literal "get_pending" for every input, so the gate read as a gap
 * whatever src/ held. The port is tools_slash_confirm_get_pending (src/tools/slash_confirm.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * tools_slash_confirm_get_pending(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_pending");
        char *r = tools_slash_confirm_get_pending(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("get_pending");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
