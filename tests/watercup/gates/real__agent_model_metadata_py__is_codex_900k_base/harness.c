/* gate: real__agent_model_metadata_py__is_codex_900k_base
 *
 * WIRED TO THE PORT (was a gap sentinel over "hello"/"world"/""/"test123"/"NULL").
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern int is_codex_900k_base(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness is_codex_900k_base <model>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_codex_900k_base");
        char txt[8];
        snprintf(txt, sizeof txt, "%s", is_codex_900k_base(argv[i]) ? "True" : "False");
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("is_codex_900k_base");
    }
    return 0;
}
