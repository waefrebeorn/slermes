/* gate: port__agent_tts_provider_py__stream
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "stream" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/tts_provider.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * tts_provider_stream(const char *text, const char *voice, const char *model,
                            const char *format);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s stream <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        const char *row3 = argv[2 + (idx + 3) % n];
        WCUP_BEGIN("stream");
        char *r = tts_provider_stream(argv[i], row1, row2, row3);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("stream");
    }
    return 0;
}
