/* gate: real__utils_py__fast_safe_load
 *
 * Was a GAP SENTINEL: it returned the literal "fast_safe_load" for every input, so the gate read as a gap
 * whatever src/ held. The port is util_fast_safe_load (src/utils/utils.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * util_fast_safe_load(const char *x);

static int g_calls = 0;

/* Fixtures carry literal "\n" / "\t" escapes because a real newline cannot ride a command line cleanly. */
static void decode_escapes(char *s) {
    char *o = s;
    for (char *p = s; *p; p++) {
        if (p[0] == '\\' && p[1] == 'n') { *o++ = '\n'; p++; }
        else if (p[0] == '\\' && p[1] == 't') { *o++ = '\t'; p++; }
        else *o++ = *p;
    }
    *o = '\0';
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("fast_safe_load");
        char *arg = strdup(argv[i]);
        decode_escapes(arg);
        char *r = util_fast_safe_load(arg);
        free(arg);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("fast_safe_load");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
