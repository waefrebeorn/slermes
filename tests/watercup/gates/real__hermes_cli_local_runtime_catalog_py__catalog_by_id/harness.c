/* gate: real__hermes_cli_local_runtime_catalog_py__catalog_by_id
 *
 * Was a GAP SENTINEL: it returned the literal "catalog_by_id" for every input, so the gate read as a gap
 * whatever src/ held. The port is catalog_by_id (src/hermes_cli/local_runtime/catalog.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * catalog_by_id(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("catalog_by_id");
        char *r = catalog_by_id(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("catalog_by_id");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
