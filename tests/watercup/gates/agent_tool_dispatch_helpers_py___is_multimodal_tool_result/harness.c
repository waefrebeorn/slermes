/* gate: agent_tool_dispatch_helpers_py___is_multimodal_tool_result
 * Calls the JSON-in/JSON-out port in src/persistence/session_turns.c.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *st_is_multimodal_tool_result_json(const char *arg);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("mm1");
        char *r = st_is_multimodal_tool_result_json(argv[i]);
        WCUP_VALSTR(r ? r : "null");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("mm1");
    }
    return 0;
}
