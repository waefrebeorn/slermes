/* gate: real__agent_model_metadata_py___get_context_cache_path
 *
 * The fixture IS the home directory: the harness sets HERMES_HOME to it before calling,
 * exactly the way the product reads it, and normalises separators so the cup compares
 * the path the two sides agree on rather than Windows' backslashes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *mm_get_context_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _get_context_cache_path <home>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_context_cache_path");
        setenv("HERMES_HOME", argv[i], 1);
        char *path = mm_get_context_cache_path();
        if (path) {
            for (char *q = path; *q; q++) if (*q == '\\') *q = '/';
        }
        WCUP_VALSTR(path ? path : "null");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(path);
        WCUP_END("_get_context_cache_path");
    }
    return 0;
}
