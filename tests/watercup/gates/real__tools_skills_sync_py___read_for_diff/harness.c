/* gate: real__tools_skills_sync_py___read_for_diff
 *
 * Was a GAP SENTINEL: it returned the literal "_read_for_diff" for every input, so the gate read as a gap
 * whatever src/ held. The port is sys_read_for_diff (src/tools/skills_sync_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * sys_read_for_diff(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_for_diff");
        char *r = sys_read_for_diff(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_for_diff");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
