/* gate: port__agent_auxiliary_client_py___anthropic_event_has_content
 *
 * WIRED TO THE PORT. The harness returned its own name, so the gate was PORT BLIND while
 * src/agent/port_auxiliary_client.c already answered: a delta counts when text/thinking/
 * partial_json/signature/citation is truthy, a start counts only for tool_use with id or name.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
#include "watercup.h"

extern int ac_anthropic_event_has_content(const json_t *event);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _anthropic_event_has_content <json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *o = json_parse(argv[i], &err);
        free(err);
        int r = ac_anthropic_event_has_content(o);
        WCUP_BEGIN("_anthropic_event_has_content");
        WCUP_VALSTR(r ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_anthropic_event_has_content");
        json_free(o);
    }
    return 0;
}
