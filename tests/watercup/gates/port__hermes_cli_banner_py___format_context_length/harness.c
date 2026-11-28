/* gate: _format_context_length(tokens) -> display string.
 *
 * The previous harness did snprintf("%d", result) on a char* return, so every cup hashed a truncated
 * POINTER -- the gate could not match a correct port. Values below are the boundaries that decide
 * between the M branch, the K branch and the bare-int branch, plus the banker's-rounding cases.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
char *banner_format_context_length(long long tokens);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gate");
        char *r = banner_format_context_length(strtoll(argv[i], NULL, 10));
        WCUP_VALSTR(r ? r : "");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
        if (r) free(r);
    }
    return 0;
}
