/* gate: real__gateway_platforms_base_py___resolve_extensionless_candidate
 *
 * Was a GAP SENTINEL: it returned the literal "_resolve_extensionless_candidate" for every input, so the gate read as a gap
 * whatever src/ held. The port is base_platform_resolve_extensionless_candidate (src/gateway/platforms/platforms_base_media.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * base_platform_resolve_extensionless_candidate(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_extensionless_candidate");
        char *r = base_platform_resolve_extensionless_candidate(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_resolve_extensionless_candidate");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
