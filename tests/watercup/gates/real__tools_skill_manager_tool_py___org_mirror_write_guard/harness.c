/* gate: real__tools_skill_manager_tool_py___org_mirror_write_guard
 *
 * Was a GAP SENTINEL: it returned the literal "_org_mirror_write_guard" for every input, so the gate read as a gap
 * whatever src/ held. The port is skillmgr_org_mirror_write_guard (src/tools/skill_mgr_tool_wrappers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skillmgr_org_mirror_write_guard(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_org_mirror_write_guard");
        char *r = skillmgr_org_mirror_write_guard(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_org_mirror_write_guard");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
