/* gate: real__gateway_delivery_py___send_result_error
 *
 * Was a GAP SENTINEL: it returned the literal "_send_result_error" for every input, so the gate read as a gap
 * whatever src/ held. The port is send_result_error (src/gateway/delivery.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * send_result_error(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_send_result_error");
        char *r = send_result_error(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_send_result_error");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
