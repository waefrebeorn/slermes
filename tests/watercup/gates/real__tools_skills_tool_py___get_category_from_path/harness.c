/* gate: real__tools_skills_tool_py___get_category_from_path
 *
 * Was a GAP SENTINEL: it returned the literal "_get_category_from_path" for every input, so the gate read as a gap
 * whatever src/ held. The port is skills_tool_category_from_path (src/tools/skills_tool.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * skills_tool_category_from_path(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_category_from_path");
        char *r = skills_tool_category_from_path(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_get_category_from_path");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
