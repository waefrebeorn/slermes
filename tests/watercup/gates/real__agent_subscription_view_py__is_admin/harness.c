/* gate: real__agent_subscription_view_py__is_admin
 *
 * Was a GAP SENTINEL: it returned the literal "is_admin" for every input, so the gate read as a gap
 * whatever src/ held. The port is subview_is_admin (src/agent/core_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool subview_is_admin(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_admin");
        bool r = subview_is_admin(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_admin");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
