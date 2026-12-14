/* gate: real__utils_py__warn_if_credential_file_broadly_readable
 *
 * Was a GAP SENTINEL: it returned the literal "warn_if_credential_file_broadly_readable" for every input, so the gate read as a gap
 * whatever src/ held. The port is util_warn_if_credential_file_broadly_readable (src/utils/utils.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool util_warn_if_credential_file_broadly_readable(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("warn_if_credential_file_broadly_readable");
        bool r = util_warn_if_credential_file_broadly_readable(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("warn_if_credential_file_broadly_readable");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
