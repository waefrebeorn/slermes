/* gate: port__gateway_channel_directory_py___normalize_adapter_channels
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_normalize_adapter_channels" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src/hermes_cli/channel_directory.c, int)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int cli_gateway_channel_directory__normalize_adapter_channels(const char *raw_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _normalize_adapter_channels <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("_normalize_adapter_channels");
        WCUP_VALINT(cli_gateway_channel_directory__normalize_adapter_channels(a0));
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_adapter_channels");
    }
    return 0;
}
