/* gate: real__gateway_platforms_base_py___path_is_within -- real port, two arguments.
 *
 * Python takes (path, root); the twin runtime passes param j>0 as inputs[(idx + j) % n], so the C must feed
 * argv[2 + ((i - 2 + 1) % n)] -- the wrapping convention the runtime documents. A one-string harness (the
 * GAP sentinel this replaces) could not express the call at all, which is why the gate could never be green.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool path_is_within(const char *path, const char *root);

static void trace_one(const char *path, const char *root) {
    WCUP_BEGIN("_path_is_within");
    bool within = path_is_within(path, root);
    WCUP_VALSTR(within ? "1" : "0");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_path_is_within");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _path_is_within <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i], argv[2 + ((i - 2 + 1) % n)]);
    }
    return 0;
}
