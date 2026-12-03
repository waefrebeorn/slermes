/* gate: port__agent_proxy_sources_iron_proxy_py___sha256_file
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_sha256_file" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/environments_file_sync.c, char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char * cli_tools_environments_file_sync__sha256_file(const char *path, char *buf, size_t bufsz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _sha256_file <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *row1 = argv[2 + (idx + 1) % n];
        const char *row2 = argv[2 + (idx + 2) % n];
        WCUP_BEGIN("_sha256_file");
        char *r = cli_tools_environments_file_sync__sha256_file(argv[i], row1, (size_t)strtol(row2, NULL, 10));
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sha256_file");
    }
    return 0;
}
