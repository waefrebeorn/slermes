/* gate: real__gateway_platforms_yuanbao_py__is_fence_atom
 *
 * Was a GAP SENTINEL: it returned the literal "is_fence_atom" for every input, so the gate read as a gap
 * whatever src/ held. The port is helpers_md_is_fence_atom (src/gateway/platforms/platforms_helpers_md.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool helpers_md_is_fence_atom(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_fence_atom");
        bool r = helpers_md_is_fence_atom(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("is_fence_atom");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
