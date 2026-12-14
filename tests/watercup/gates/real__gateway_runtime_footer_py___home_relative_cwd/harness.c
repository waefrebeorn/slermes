/* gate: real__gateway_runtime_footer_py___home_relative_cwd
 *
 * Was a GAP SENTINEL: it returned the literal "_home_relative_cwd" for every input, so the gate read as a gap
 * whatever src/ held. The port is home_relative_cwd (src/gateway/runtime_footer.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * home_relative_cwd(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_home_relative_cwd");
        char *r = home_relative_cwd(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_home_relative_cwd");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
