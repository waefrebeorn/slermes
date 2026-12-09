/* gate: acp_adapter_entry_py__main
 * Traced copy of acpe_main with the port's REAL signature
 * (const char *const *argv). The previous declaration took
 * a single const char*, so the port read the string bytes
 * as an argv pointer array and crashed (0xC0000005).
 * Renders VALINT(rc); the twin renders the same int shape
 * for the --version arm.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int acpe_main(const char *const *argv);

static void trace_one(const char *input) {
    WCUP_BEGIN("acpe_main");
    const char *argv[2];
    argv[0] = input;
    argv[1] = NULL;
    int result = acpe_main(argv);
    WCUP_VALINT(result);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("acpe_main");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s acpe_main <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
