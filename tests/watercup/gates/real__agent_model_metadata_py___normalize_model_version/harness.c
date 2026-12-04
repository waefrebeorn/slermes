/* gate: real__agent_model_metadata_py___normalize_model_version
 *
 * WIRED TO THE PORT. Port: src/agent/port_model_metadata.c::mm_normalize_model_version.
 * Python: model.replace(".", "-") -- EVERY dot, no stripping, no case folding.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *mm_normalize_model_version(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _normalize_model_version <arg>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_model_version");
        char *r = mm_normalize_model_version(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_normalize_model_version");
    }
    return 0;
}
