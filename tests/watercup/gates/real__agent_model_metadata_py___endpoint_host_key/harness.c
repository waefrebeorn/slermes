/* gate: real__agent_model_metadata_py___endpoint_host_key
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/model_metadata.c::mm_endpoint_host_key.
 * Python: normalize, urlparse, then f"{hostname}:{port or (443 if https else 80)}".
 * The old body returned the bare host in both branches and never applied a port,
 * so https://h:8443 and https://h:443 shared one cache key. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *mm_endpoint_host_key(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness mm_endpoint_host_key <input>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_endpoint_host_key");
        char *r = mm_endpoint_host_key(argv[i]);
        WCUP_VALSTR(r ? r : "null");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_endpoint_host_key");
    }
    return 0;
}
