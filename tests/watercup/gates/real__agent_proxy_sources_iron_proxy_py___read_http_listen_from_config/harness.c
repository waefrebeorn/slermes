/* gate: real__agent_proxy_sources_iron_proxy_py___read_http_listen_from_config
 *
 * Was a GAP SENTINEL: it returned the literal "_read_http_listen_from_config" for every input, so the gate read as a gap
 * whatever src/ held. The port is ipx_read_http_listen_from_config (src/agent/proxy_sources/iron_proxy_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * ipx_read_http_listen_from_config(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_http_listen_from_config");
        char *r = ipx_read_http_listen_from_config(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_http_listen_from_config");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
