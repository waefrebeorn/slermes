/* gate: real__tools_react_to_message_tool_py__check_react_requirements
 *
 * Was a GAP SENTINEL: it returned the literal "check_react_requirements" for every input, so the gate read as a gap
 * whatever src/ held. The port is react_check_requirements (src/hermes_cli/util_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool react_check_requirements(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("check_react_requirements");
        bool r = react_check_requirements(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("check_react_requirements");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
