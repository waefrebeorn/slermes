/* gate: format_epoch(ts) -> "%Y-%m-%d %H:%M" or "-".
 * Both sides use local time, so the gate is timezone-neutral on a single host. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
char *hermes_cli_session_filters_format_epoch(const char *value);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gate");
        char *r = hermes_cli_session_filters_format_epoch(argv[i]);
        WCUP_VALSTR(r ? r : "-");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
        if (r) free(r);
    }
    return 0;
}
