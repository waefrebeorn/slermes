/* gate: real__agent_model_metadata_py___is_connect_timeout
 *
 * WIRED TO THE PORT (was a gap sentinel over junk strings).
 *
 * Python asks isinstance(exc, httpx.ConnectTimeout) -- ONE exact class. The gate passes
 * the exception's CLASS NAME and the twin builds the real httpx object from it, so both
 * sides answer the same question. Subclasses of httpx.ConnectTimeout would be True in
 * Python and False here; no such class exists in the tree.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern bool mm_is_connect_timeout(const char *exc_type);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _is_connect_timeout <ClassOrModule.Class>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_connect_timeout");
        char txt[8];
        snprintf(txt, sizeof txt, "%s", mm_is_connect_timeout(argv[i]) ? "True" : "False");
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_is_connect_timeout");
    }
    return 0;
}
