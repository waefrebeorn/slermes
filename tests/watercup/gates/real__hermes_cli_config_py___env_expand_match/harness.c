/* gate: real__hermes_cli_config_py___env_expand_match
 *
 * Fixtures are match-group-1 (inner) strings. WC_TVAR/WC_EMPTY are set
 * in the environment on both sides (mode-env pattern); misses must keep
 * the literal "${inner}" placeholder, per LIVE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *config_py_env_expand_match(const char *inner);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _env_expand_match <fixture>...\n", argv[0]); return 2; }
    setenv("WC_TVAR", "tval", 1);
    setenv("WC_EMPTY", "", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_env_expand_match");
        char *res = config_py_env_expand_match(argv[i]);
        WCUP_VALSTR(res ? res : "NULL");
        free(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_env_expand_match");
    }
    return 0;
}
