/* gate: real__gateway_platforms_api_server_py___browser_control_transport_family
 *
 * Was a GAP SENTINEL: it returned the literal "_browser_control_transport_family" for every input, so the gate read as a gap
 * whatever src/ held. The port is apisg_browser_control_transport_family (src/gateway/platforms/api_server_adapter_gaps.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * apisg_browser_control_transport_family(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_browser_control_transport_family");
        const char *r = apisg_browser_control_transport_family(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_browser_control_transport_family");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
