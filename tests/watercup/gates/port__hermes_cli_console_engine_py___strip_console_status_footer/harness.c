/* gate: port__hermes_cli_console_engine_py___strip_console_status_footer — traced copy
 * of console_engine_strip_status_footer. The port returns char* (a string); the
 * harness cups that string (the earlier copy declared it int and cupped the return
 * value, which produced a false mismatch on every input). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *console_engine_strip_status_footer(const char *input);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage\n"); return 2; }
    for (int i = 2; i < argc; i++) {
        const char *a0 = strcmp(argv[i], "NULL") ? argv[i] : NULL;
        WCUP_BEGIN("console_engine_strip_status_footer");
        char *r = console_engine_strip_status_footer(a0);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("console_engine_strip_status_footer");
        free(r);
    }
    return 0;
}
