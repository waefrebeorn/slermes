/* gate: port__agent_transcription_provider_py__display_name
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "display_name" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/transcription_provider.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * cli_agent_transcription_provider_display_name(const char *provider_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s display_name <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("display_name");
        char *r = cli_agent_transcription_provider_display_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("display_name");
    }
    return 0;
}
