/* gate: port__agent_error_classifier_py___model_id_missing_known_prefix
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_model_id_missing_known_prefix" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/error_classifier.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int cli_agent_error_classifier_model_id_missing_known_prefix(const char *model, const char *provider);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _model_id_missing_known_prefix <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_model_id_missing_known_prefix");
        int r = (int)cli_agent_error_classifier_model_id_missing_known_prefix(argv[i], row1);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_model_id_missing_known_prefix");
    }
    return 0;
}
