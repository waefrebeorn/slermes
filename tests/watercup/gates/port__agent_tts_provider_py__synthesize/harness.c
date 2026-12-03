/* gate: port__agent_tts_provider_py__synthesize
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "synthesize" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/tts_provider.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * tts_provider_synthesize(const char *text, const char *output_path,
                                const char *voice, const char *model, float speed,
                                const char *format);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s synthesize <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        const char *a2 = strcmp(argv[2 + (idx + 2) % n], "NULL") ? argv[2 + (idx + 2) % n] : NULL;
        const char *a3 = strcmp(argv[2 + (idx + 3) % n], "NULL") ? argv[2 + (idx + 3) % n] : NULL;
        const char *a5 = strcmp(argv[2 + (idx + 5) % n], "NULL") ? argv[2 + (idx + 5) % n] : NULL;
        WCUP_BEGIN("synthesize");
        char *r = tts_provider_synthesize(a0, a1, a2, a3, strtod(argv[2 + (idx + 4) % n], NULL), a5);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("synthesize");
    }
    return 0;
}
