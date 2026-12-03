/* gate: port__tools_discord_tool_py___channel_type_name
 *
 * WIRED TO THE PORT. This harness used to be a gap sentinel: it returned the literal
 * string "_channel_type_name" without calling anything, so the gate reported PORT BLIND on
 * every input whatever the port did. The port exists (src\hermes_cli\discord_helpers.c, const char *)
 * and is called below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern const char * discord_channel_type_name(int type);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _channel_type_name <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        (void)idx;
        (void)n;
        WCUP_BEGIN("_channel_type_name");
        char *r = discord_channel_type_name((int)strtol(argv[i], NULL, 10));
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_channel_type_name");
    }
    return 0;
}
