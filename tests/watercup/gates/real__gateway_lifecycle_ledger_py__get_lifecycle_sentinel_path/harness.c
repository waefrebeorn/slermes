/* gate: real__gateway_lifecycle_ledger_py__get_lifecycle_sentinel_path
 *
 * Was a GAP SENTINEL: it returned the literal "get_lifecycle_sentinel_path" for every input, so the gate read as a gap
 * whatever src/ held. The port is llg_get_lifecycle_sentinel_path (src/gateway/lifecycle_ledger.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * llg_get_lifecycle_sentinel_path(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_lifecycle_sentinel_path");
        char *r = llg_get_lifecycle_sentinel_path(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("get_lifecycle_sentinel_path");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
