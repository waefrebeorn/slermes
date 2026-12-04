/* gate: real__agent_model_metadata_py___model_name_suggests_minimax
 *
 * WIRED TO THE PORT (was a gap sentinel over "hello"/"world"/""/"test123"/"NULL").
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern int mm_model_name_suggests_minimax(const char *model);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _model_name_suggests_minimax <model>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_model_name_suggests_minimax");
        char txt[8];
        snprintf(txt, sizeof txt, "%s", mm_model_name_suggests_minimax(argv[i]) ? "True" : "False");
        WCUP_VALSTR(txt);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_model_name_suggests_minimax");
    }
    return 0;
}
