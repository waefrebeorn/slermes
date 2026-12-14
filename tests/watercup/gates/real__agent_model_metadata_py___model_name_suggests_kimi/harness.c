/* gate: real__agent_model_metadata_py___model_name_suggests_kimi
 *
 * Was a GAP SENTINEL: it returned the literal "_model_name_suggests_kimi" for every input, so the gate read as a gap
 * whatever src/ held. The port is mmd_model_name_suggests_kimi (src/agent/model_metadata_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool mmd_model_name_suggests_kimi(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_model_name_suggests_kimi");
        bool r = mmd_model_name_suggests_kimi(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_model_name_suggests_kimi");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
