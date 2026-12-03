/* gate: agent_image_routing_py___should_probe_ollama_vision
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_should_probe_ollama_vision" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/agent/image_routing.c, bool)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool should_probe_ollama_vision(const char *provider, const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _should_probe_ollama_vision <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        WCUP_BEGIN("_should_probe_ollama_vision");
        int r = (int)should_probe_ollama_vision(argv[i], row1);
        WCUP_VALSTR(r ? "True" : "False");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_should_probe_ollama_vision");
    }
    return 0;
}
