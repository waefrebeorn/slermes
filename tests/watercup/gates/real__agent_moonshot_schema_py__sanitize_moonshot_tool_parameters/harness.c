/* gate: real__agent_moonshot_schema_py__sanitize_moonshot_tool_parameters
 *
 * Was a GAP SENTINEL: it returned the literal "sanitize_moonshot_tool_parameters" for every input, so the gate read as a gap
 * whatever src/ held. The port is msc_sanitize_moonshot_tool_parameters (src/agent/moonshot_schema_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * msc_sanitize_moonshot_tool_parameters(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("sanitize_moonshot_tool_parameters");
        char *r = msc_sanitize_moonshot_tool_parameters(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("sanitize_moonshot_tool_parameters");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
