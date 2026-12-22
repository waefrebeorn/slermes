/* gate: _parent_can_emit_tool_calls
 * Wired harness: calls parent_can_emit_tool_calls
 * (background_review_ports.c) with the fixture object as the
 * agent node (client / client_class sub-objects mirror the
 * strengthened twin's instance/class attrs). The previous
 * harness echoed the fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool parent_can_emit_tool_calls(const json_t *agent);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parent_can_emit_tool_calls");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        WCUP_VALSTR(parent_can_emit_tool_calls(fx) ? "True" : "False");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parent_can_emit_tool_calls");
    }
    return 0;
}
