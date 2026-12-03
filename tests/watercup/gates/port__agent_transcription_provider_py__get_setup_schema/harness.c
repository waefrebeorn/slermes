/* gate: port__agent_transcription_provider_py__get_setup_schema
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "get_setup_schema" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/transcription_provider.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * cli_agent_transcription_provider_get_setup_schema(const char *provider_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_setup_schema <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("get_setup_schema");
        char *r = cli_agent_transcription_provider_get_setup_schema(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_setup_schema");
    }
    return 0;
}
