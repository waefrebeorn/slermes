/* gate: part__cli_py__chat
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "chat" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/helpers2.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int cl2_chat(const char *message, const char *session_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s chat <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("chat");
        WCUP_VALINT(cl2_chat(argv[i], row1));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("chat");
    }
    return 0;
}
