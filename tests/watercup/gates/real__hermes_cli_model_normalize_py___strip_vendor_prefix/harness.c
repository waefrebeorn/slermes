/* gate: real__hermes_cli_model_normalize_py___strip_vendor_prefix
 *
 * Was a GAP SENTINEL: it returned the literal "_strip_vendor_prefix" for every input, so the gate read as a gap
 * whatever src/ held. The port is hcli_strip_vendor_prefix (src/hermes_cli/util_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * hcli_strip_vendor_prefix(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_vendor_prefix");
        char *r = hcli_strip_vendor_prefix(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_strip_vendor_prefix");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
