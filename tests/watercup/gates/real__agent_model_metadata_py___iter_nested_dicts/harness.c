/* gate: real__agent_model_metadata_py___iter_nested_dicts
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Python is a DFS generator: dict yields itself first (insertion order of
 * values), list recurses into items. Ordering decides _extract_first_int. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern char *mmd_iter_nested_dicts(const char *json);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness mmd_iter_nested_dicts <input>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_iter_nested_dicts");
        char *r = mmd_iter_nested_dicts(argv[i]);
        WCUP_VALSTR(r ? r : "[]");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_iter_nested_dicts");
    }
    return 0;
}
