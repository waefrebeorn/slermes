/* gate: real__hermes_cli_web_server_py___host_header_hostname
 *
 * Was a GAP SENTINEL: it returned the literal "_host_header_hostname" for every input, so the gate read as a gap
 * whatever src/ held. The port is w18_webserver_e8a789_host_header_hostname (src/hermes_cli/web_server_boundary.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * w18_webserver_e8a789_host_header_hostname(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_host_header_hostname");
        const char *r = w18_webserver_e8a789_host_header_hostname(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_host_header_hostname");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
