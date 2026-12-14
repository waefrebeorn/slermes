/* gate: real__tools_skills_hub_py___hermes_index_cache_file
 *
 * Was a GAP SENTINEL: it returned the literal "_hermes_index_cache_file" for every input, so the gate read as a gap
 * whatever src/ held. The port is skills_hub_index_cache_file (src/skills_hub.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * skills_hub_index_cache_file(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_hermes_index_cache_file");
        const char *r = skills_hub_index_cache_file(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_hermes_index_cache_file");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
