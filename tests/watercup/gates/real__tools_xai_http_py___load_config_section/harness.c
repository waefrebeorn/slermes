/* gate: real__tools_xai_http_py___load_config_section
 *
 * Was a GAP SENTINEL: it returned the literal "_load_config_section" for every input, so the gate read as a gap
 * whatever src/ held. The port is cli_tools_xai_http__load_config_section (src/tools/port_tools_xai_http.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cli_tools_xai_http__load_config_section(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_load_config_section");
        char *r = cli_tools_xai_http__load_config_section(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_load_config_section");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
