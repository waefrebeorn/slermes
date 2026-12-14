/* gate: real__gateway_delivery_py___classify_dead_from_error_text
 *
 * Was a GAP SENTINEL: it returned the literal "_classify_dead_from_error_text" for every input, so the gate read as a gap
 * whatever src/ held. The port is classify_dead_from_error_text (src/gateway/delivery.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * classify_dead_from_error_text(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_dead_from_error_text");
        char *r = classify_dead_from_error_text(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_classify_dead_from_error_text");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
