/* gate: real__agent_skill_utils_py__read_active_org_id
 *
 * Was a GAP SENTINEL: it returned the literal "read_active_org_id" for every input, so the gate read as a gap
 * whatever src/ held. The port is skillu_read_active_org_id (src/agent/skill_utils_wrappers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skillu_read_active_org_id(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("read_active_org_id");
        char *r = skillu_read_active_org_id(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("read_active_org_id");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
