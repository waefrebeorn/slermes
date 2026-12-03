/* gate: gateway_platforms_base_py___match_extensionless_path
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "stts_match_extensionless_path" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/gateway/streaming_tts_consumer.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool stts_match_extensionless_path(const char *path, const char *ext);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s stts_match_extensionless_path <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("stts_match_extensionless_path");
        int r = (int)stts_match_extensionless_path(argv[i], row1);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("stts_match_extensionless_path");
    }
    return 0;
}
