/* gate: real__agent_prompt_cache_boundary_py__find_stable_prefix
 *
 * Was a GAP SENTINEL: it returned the literal "find_stable_prefix" for every input, so the gate read as a gap
 * whatever src/ held. The port is pcache_find_stable_prefix (src/agent/prompt_cache_boundary.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * pcache_find_stable_prefix(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("find_stable_prefix");
        char *r = pcache_find_stable_prefix(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("find_stable_prefix");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
