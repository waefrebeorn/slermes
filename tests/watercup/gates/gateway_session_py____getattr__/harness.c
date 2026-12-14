/* gate: gateway_session_py____getattr__
 *
 * Was a GAP SENTINEL: it returned the literal "__getattr__" for every input, so the gate read as a gap
 * whatever src/ held. The port is session_dunder_getattr (src/gateway/gw_session.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool session_dunder_getattr(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("__getattr__");
        bool r = session_dunder_getattr(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("__getattr__");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
