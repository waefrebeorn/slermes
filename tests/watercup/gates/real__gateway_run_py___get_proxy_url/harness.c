/* gate: real__gateway_run_py___get_proxy_url
 *
 * Was a GAP SENTINEL: it returned the literal "_get_proxy_url" for every input, so the gate read as a gap
 * whatever src/ held. The port is gw_get_proxy_url (src/gateway/run_pure2.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * gw_get_proxy_url(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_proxy_url");
        char *r = gw_get_proxy_url(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_get_proxy_url");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
