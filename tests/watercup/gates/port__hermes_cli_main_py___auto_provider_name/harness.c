/* gate: port__hermes_cli_main_py___auto_provider_name
 *
 * Was a GAP SENTINEL: it returned the literal "_auto_provider_name" for every input, so the gate read as a gap
 * whatever src/ held. The port is mainprovid_auto_provider_name (src/hermes_cli/main_provider_setup.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mainprovid_auto_provider_name(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_auto_provider_name");
        char *r = mainprovid_auto_provider_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_auto_provider_name");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
