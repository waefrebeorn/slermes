/* gate: port__hermes_cli_web_server_py___audio_extension_for_mime
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_audio_extension_for_mime" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\web_server.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * audio_extension_for_mime(const char *mime_type);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _audio_extension_for_mime <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_audio_extension_for_mime");
        char *r = audio_extension_for_mime(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_audio_extension_for_mime");
    }
    return 0;
}
