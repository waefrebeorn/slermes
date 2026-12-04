/* gate: port__agent_auxiliary_client_py___codex_event_has_content
 *
 * WIRED TO THE PORT, and the target module was wrong: _codex_event_has_content lives in
 * agent/codex_runtime.py, not agent/auxiliary_client.py, so the twin had nothing to call.
 * A progress delta counts when its delta is non-empty; an output_item.added counts only for a
 * function_call item carrying id/call_id/name/arguments (an empty arguments string is fine --
 * the item is still a real tool call, which is what the API emits first).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
#include "watercup.h"

extern int codex_event_has_content(const json_t *event);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _codex_event_has_content <json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *o = json_parse(argv[i], &err);
        free(err);
        int r = codex_event_has_content(o);
        WCUP_BEGIN("_codex_event_has_content");
        WCUP_VALSTR(r ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_codex_event_has_content");
        json_free(o);
    }
    return 0;
}
