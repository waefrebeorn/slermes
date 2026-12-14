/* gate: real__tools_computer_use_backend_py__key
 *
 * Was a GAP SENTINEL: it returned the literal "key" for every input, so the gate read as a gap
 * whatever src/ held. The port is cub_key (src/tools/computer_use/cua_backend_helpers2.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cub_key(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("key");
        char *r = cub_key(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("key");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
