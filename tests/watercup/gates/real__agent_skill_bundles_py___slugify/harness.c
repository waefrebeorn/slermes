/* gate: real__agent_skill_bundles_py___slugify
 *
 * Was a GAP SENTINEL: it returned the literal "_slugify" for every input, so the gate read as a gap
 * whatever src/ held. The port is sbd_slugify (src/agent/skill_bundles_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * sbd_slugify(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_slugify");
        char *r = sbd_slugify(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_slugify");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
