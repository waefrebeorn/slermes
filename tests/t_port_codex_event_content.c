/* t_port_codex_event_content.c — harness for auxiliary_client_gaps.c codex_event_has_content.
 * Reads a JSON event object, emits {"event":...,"out":0|1}.
 * Gate: run_one_oracle.sh codex_event_content oracle_codex_event_content.py ""
 *       "src/agent/auxiliary_client_gaps.o lib/libjson/json.o"
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int codex_event_has_content(const json_t *event);

int main(void) {
    char line[8192];
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *root = json_parse(line, NULL);
        if (!root) continue;
        /* The record shape is {"event": <event>, "out": N}, and the event used to be the WHOLE LINE -- so feeding a
         * record back in wrapped it once more, and after one bake every case handed codex_event_has_content a
         * {"event":..., "out":...} wrapper instead of an event. It answered 0 for all twelve cases: a constant, which
         * is the definition of a gate that cannot fail. Unwrap to the innermost object that has no "event" key. */
        json_t *in = json_obj_get(root, "event");
        if (!in || in->type != JSON_OBJECT) in = root;
        for (int d = 0; d < 8; d++) {
            json_t *n = json_obj_get(in, "event");
            if (!n || n->type != JSON_OBJECT) break;
            in = n;
        }
        int out = codex_event_has_content(in);
        printf("{\"event\":");
        char *s = json_dumps(in, 0);
        if (s) { fputs(s, stdout); free(s); } else fputs("null", stdout);
        printf(",\"out\":%d}\n", out);
        json_free(root);
    }
    return 0;
}
