/* gate: real__utils_py__normalize_proxy_env_vars
 *
 * Was a GAP SENTINEL: it returned the literal "normalize_proxy_env_vars" for every input, so the gate read as a gap
 * whatever src/ held. The port is util_normalize_proxy_env_vars (src/utils/utils.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * util_normalize_proxy_env_vars(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("normalize_proxy_env_vars");
        char *r = util_normalize_proxy_env_vars(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("normalize_proxy_env_vars");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
