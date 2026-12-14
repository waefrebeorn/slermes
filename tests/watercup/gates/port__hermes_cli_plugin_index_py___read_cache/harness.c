/* gate: port__hermes_cli_plugin_index_py___read_cache
 *
 * Was a GAP SENTINEL: it returned the literal "_read_cache" for every input, so the gate read as a gap
 * whatever src/ held. The port is skills_hub_read_cache (src/tools/skills_hub.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skills_hub_read_cache(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_cache");
        char *r = skills_hub_read_cache(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_cache");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
