/* gate: real__agent_image_routing_py___coerce_mode
 *
 * Was a GAP SENTINEL: it returned the literal "_coerce_mode" for every input, so the gate read as a gap
 * whatever src/ held. The port is imgr_coerce_mode (src/agent/image_routing_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * imgr_coerce_mode(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_mode");
        char *r = imgr_coerce_mode(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_coerce_mode");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
