/* gate: model_metadata_is_local_endpoint
 * links the REAL C port: src/agent/port_model_metadata.c::mm_is_local_endpoint
 * LIVE twin: agent/model_metadata.py::is_local_endpoint
 *
 * OBSERVABLE = "true"/"false".
 *
 * What this gate used to be: a traced copy of src/agent/provider_metadata.c::is_local_endpoint (a SECOND,
 * older implementation that no production caller uses -- process_transport.c calls mm_is_local_endpoint), and
 * a B1..B5 rung ladder that the Python twin had to reproduce branch-for-branch. Its five fixtures were
 * "hello", "world", "", "test123", "NULL" -- strings that are not endpoints at all, so the ladder was the only
 * thing measured and nothing about local-endpoint detection was.
 *
 * Fixtures below are actual base URLs covering each range the reference documents: loopback, RFC-1918 (all
 * three blocks), link-local, Tailscale CGNAT, container-internal DNS, an unqualified host, a bracketed IPv6
 * loopback, and public hosts that must answer false.
 */
#include <stdio.h>
#include <string.h>
#include "watercup.h"

int mm_is_local_endpoint(const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <base_url>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_local_endpoint");
        const char *url = strcmp(argv[i], "NULL") == 0 ? NULL : argv[i];
        int r = mm_is_local_endpoint(url ? url : "");
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("is_local_endpoint");
    }
    return 0;
}
