/* gate: real__gateway_platforms_api_server_py____repr__
 *
 * Was a GAP SENTINEL: it returned the literal "__repr__" for every input, so the gate read as a gap
 * whatever src/ held. The port is apisg_artifact_scope_facade_repr (src/gateway/platforms/api_server_adapter_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * apisg_artifact_scope_facade_repr(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("__repr__");
        char *r = apisg_artifact_scope_facade_repr(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("__repr__");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
