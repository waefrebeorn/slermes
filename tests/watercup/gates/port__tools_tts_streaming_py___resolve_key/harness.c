/* gate: port__tools_tts_streaming_py___resolve_key
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_resolve_key" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\tools\tts_streaming_ports.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * stts_resolve_key(const char *env_var, const char *provider_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _resolve_key <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        const char *a1 = strcmp(argv[2 + (idx + 1) % n], "NULL") ? argv[2 + (idx + 1) % n] : NULL;
        WCUP_BEGIN("_resolve_key");
        char *r = stts_resolve_key(a0, a1);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_key");
    }
    return 0;
}
