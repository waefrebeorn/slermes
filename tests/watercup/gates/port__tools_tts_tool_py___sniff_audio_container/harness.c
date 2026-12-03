/* gate: port__tools_tts_tool_py___sniff_audio_container
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_sniff_audio_container" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\tools\tts_tool_ports.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * tts_sniff_audio_container(const char *path);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _sniff_audio_container <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_sniff_audio_container");
        char *r = tts_sniff_audio_container(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sniff_audio_container");
    }
    return 0;
}
