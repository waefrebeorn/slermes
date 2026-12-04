/* gate: real__agent_model_metadata_py___model_name_suggests_minimax_m3
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Python is exactly `"minimax-m3" in model.lower()`. The old port ALSO accepted
 * the underscore form `minimax_m3`, i.e. it answered true for an id live Python
 * treats as a different model. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern int mmd_model_name_suggests_minimax_m3(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness mmd_model_name_suggests_minimax_m3 <input>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_model_name_suggests_minimax_m3");
        WCUP_VALSTR(mmd_model_name_suggests_minimax_m3(argv[i]) ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_model_name_suggests_minimax_m3");
    }
    return 0;
}
