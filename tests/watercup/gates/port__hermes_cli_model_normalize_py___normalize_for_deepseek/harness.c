/* gate: port__hermes_cli_model_normalize_py___normalize_for_deepseek
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_normalize_for_deepseek" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\model_normalize.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * model_normalize_for_deepseek(const char *model_name);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _normalize_for_deepseek <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_normalize_for_deepseek");
        char *r = model_normalize_for_deepseek(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_for_deepseek");
    }
    return 0;
}
