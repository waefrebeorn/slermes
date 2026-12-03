/* gate: port__agent_error_classifier_py___extract_message
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_extract_message" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/error_classifier.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * cli_agent_error_classifier__extract_message(const char *error_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _extract_message <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_extract_message");
        char *r = cli_agent_error_classifier__extract_message(a0);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_extract_message");
    }
    return 0;
}
