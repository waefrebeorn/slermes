/* gate: real__gateway_shutdown_flush_py___serialise_value
 *
 * Was a GAP SENTINEL: it returned the literal "_serialise_value" for every input, so the gate read as a gap
 * whatever src/ held. The port is shutdown_flush_serialise_value (src/gateway/shutdown_flush.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * shutdown_flush_serialise_value(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_serialise_value");
        char *r = shutdown_flush_serialise_value(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_serialise_value");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
