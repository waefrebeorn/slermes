/* gate: real__tools_skills_sync_py___index_installed_skill_dirs_by_name
 *
 * Was a GAP SENTINEL: it returned the literal "_index_installed_skill_dirs_by_name" for every input, so the gate read as a gap
 * whatever src/ held. The port is skillsync_index_installed_skill_dirs_by_name (src/tools/skills_sync.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skillsync_index_installed_skill_dirs_by_name(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_index_installed_skill_dirs_by_name");
        char *r = skillsync_index_installed_skill_dirs_by_name(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_index_installed_skill_dirs_by_name");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
