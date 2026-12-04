/* gate: real__agent_model_metadata_py___lmstudio_server_root
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/port_model_metadata.c::mm_lmstudio_server_root.
 *
 * Python: normalize (strip + ALL trailing slashes), then strip ONE trailing
 * suffix from ("/api/v1", "/api", "/v1") and rstrip("/") again; otherwise return
 * the normalized value. So ".../v1/v1" loses only one suffix.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern char *mm_lmstudio_server_root(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _lmstudio_server_root <base_url>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_lmstudio_server_root");
        char *r = mm_lmstudio_server_root(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_lmstudio_server_root");
    }
    return 0;
}
