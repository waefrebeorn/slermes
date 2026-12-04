/* gate: real__agent_model_metadata_py___bare_codex_slug
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/port_model_metadata.c::mm_bare_codex_slug.
 *
 * Python: (model or "").strip().lower().rsplit("/", 1)[-1] -- strip, lowercase,
 * then the LAST slash segment (a trailing slash therefore yields ""). This is the
 * single source of truth for -900k eligibility, so the slug shape decides model
 * routing.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *mm_bare_codex_slug(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _bare_codex_slug <model>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_bare_codex_slug");
        char *r = mm_bare_codex_slug(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_bare_codex_slug");
    }
    return 0;
}
