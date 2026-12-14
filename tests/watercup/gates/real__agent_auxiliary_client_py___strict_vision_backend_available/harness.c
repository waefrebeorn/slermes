/* gate: real__agent_auxiliary_client_py___strict_vision_backend_available
 *
 * Was a GAP SENTINEL: it returned the literal "_strict_vision_backend_available" for every input, so the gate read as a gap
 * whatever src/ held. The port is auxc_strict_vision_backend_available (src/agent/auxiliary_client.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool auxc_strict_vision_backend_available(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strict_vision_backend_available");
        bool r = auxc_strict_vision_backend_available(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_strict_vision_backend_available");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
