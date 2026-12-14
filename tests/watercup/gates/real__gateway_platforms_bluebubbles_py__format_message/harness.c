/* gate: real__gateway_platforms_bluebubbles_py__format_message
 *
 * Was a GAP SENTINEL: it returned the literal "format_message" for every input, so the gate read as a gap
 * whatever src/ held. The port is bb_format_message (src/plugins/platforms/bluebubbles/bluebubbles_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * bb_format_message(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_message");
        char *r = bb_format_message(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("format_message");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
