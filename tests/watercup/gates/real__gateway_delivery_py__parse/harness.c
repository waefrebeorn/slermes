/* gate: real__gateway_delivery_py__parse
 *
 * Was a GAP SENTINEL: it returned the literal "parse" for every input, so the gate read as a gap
 * whatever src/ held. The port is gw_delivery_parse_target (src/gateway/delivery.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * gw_delivery_parse_target(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("parse");
        char *r = gw_delivery_parse_target(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("parse");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
