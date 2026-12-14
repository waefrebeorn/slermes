/* gate: real__agent_moonshot_schema_py___fill_missing_type
 *
 * Was a GAP SENTINEL: it returned the literal "_fill_missing_type" for every input, so the gate read as a gap
 * whatever src/ held. The port is msc_fill_missing_type (src/agent/moonshot_schema_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * msc_fill_missing_type(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_fill_missing_type");
        char *r = msc_fill_missing_type(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_fill_missing_type");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
