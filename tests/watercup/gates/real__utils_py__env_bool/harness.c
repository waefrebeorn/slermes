/* gate: real__utils_py__env_bool
 *
 * Was a GAP SENTINEL: it returned the literal "env_bool" for every input, so the gate read as a gap
 * whatever src/ held. The port is util_env_bool (src/utils/utils.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool util_env_bool(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("env_bool");
        bool r = util_env_bool(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("env_bool");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
