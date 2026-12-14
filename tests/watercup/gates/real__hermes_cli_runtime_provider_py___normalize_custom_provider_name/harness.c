/* gate: real__hermes_cli_runtime_provider_py___normalize_custom_provider_name
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_custom_provider_name" for every input, so the gate read as a gap
 * whatever src/ held. The port is provider_normalize_custom_name (src/hermes_cli/provider_registry.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * provider_normalize_custom_name(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_custom_provider_name");
        char *r = provider_normalize_custom_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_custom_provider_name");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
