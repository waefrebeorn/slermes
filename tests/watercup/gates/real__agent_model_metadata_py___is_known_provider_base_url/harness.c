/* gate: real__agent_model_metadata_py___is_known_provider_base_url
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Python is one line: `return _infer_provider_from_url(base_url) is not None`, so the
 * C is the same one line over mm_infer_provider_from_url -- the gate exists to keep a
 * future "optimisation" from growing a second, divergent recogniser next to it.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern const char *mm_infer_provider_from_url(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _is_known_provider_base_url <base_url>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_known_provider_base_url");
        const char *r = mm_infer_provider_from_url(argv[i]);
        WCUP_VALSTR(r != NULL ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_is_known_provider_base_url");
    }
    return 0;
}
