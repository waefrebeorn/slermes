/* gate: real__tools_skills_tool_py___plugin_skill_linked_files
 *
 * Was a GAP SENTINEL: it returned the literal "_plugin_skill_linked_files" for every input, so the gate read as a gap
 * whatever src/ held. The port is skillstool_plugin_skill_linked_files (src/tools/skills_tool_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skillstool_plugin_skill_linked_files(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_plugin_skill_linked_files");
        char *r = skillstool_plugin_skill_linked_files(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_plugin_skill_linked_files");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
