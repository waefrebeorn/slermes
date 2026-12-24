/* generated gate (rebuild): agent_tool_result_classificati_tool_may_have_side_effect  <- tools/results.py::tool_may_have_side_effect
 * C prototype: int agent_tool_result_classificati_tool_may_have_side_effect(const char *arg) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern int agent_tool_result_classificati_tool_may_have_side_effect(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("agent_tool_result_classificati_tool_may_have_side_effect");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        int r = agent_tool_result_classificati_tool_may_have_side_effect(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("agent_tool_result_classificati_tool_may_have_side_effect");
    }
    return 0;
}
