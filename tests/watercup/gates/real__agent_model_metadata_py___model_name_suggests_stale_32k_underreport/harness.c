/* gate: real__agent_model_metadata_py___model_name_suggests_stale_32k_underreport
 *
 * WIRED TO THE PORT. Port: src/agent/port_model_metadata.c::mm_model_name_suggests_stale_32k_underreport.
 * Python composes _model_name_suggests_kimi (startswith "kimi" OR "moonshot" in lower) with
 * _model_name_suggests_minimax (startswith "minimax" OR "minimaxai/" in lower). The C inlines
 * both tests; these fixtures are what keep that inline copy honest as the Python composes.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern int mm_model_name_suggests_stale_32k_underreport(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _model_name_suggests_stale_32k_underreport <model>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_model_name_suggests_stale_32k_underreport");
        int r = mm_model_name_suggests_stale_32k_underreport(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_model_name_suggests_stale_32k_underreport");
    }
    return 0;
}
