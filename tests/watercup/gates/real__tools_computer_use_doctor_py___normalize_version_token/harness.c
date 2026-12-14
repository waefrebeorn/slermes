/* gate: real__tools_computer_use_doctor_py___normalize_version_token
 *
 * Was a GAP SENTINEL: it returned the literal "_normalize_version_token" for every input, so the gate read as a gap
 * whatever src/ held. The port is cua_doctor_normalize_version_token (src/tools/computer_use/cua_doctor.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cua_doctor_normalize_version_token(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_version_token");
        char *r = cua_doctor_normalize_version_token(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_normalize_version_token");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
