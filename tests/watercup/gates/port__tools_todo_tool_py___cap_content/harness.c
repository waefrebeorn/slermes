/* gate: port__tools_todo_tool_py___cap_content
 *
 * Was a GAP SENTINEL: it returned the literal "_cap_content" for every input, so the gate read as a gap
 * whatever src/ held. The port is todo_tool__cap_content (src/tools/todo_tool.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * todo_tool__cap_content(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cap_content");
        char *r = todo_tool__cap_content(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_cap_content");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
