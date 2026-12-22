/* gate: _classify_tool_call_orphans
 * Wired harness: calls classify_tool_call_orphans
 * (agent_runtime_helpers_gaps.c) and renders the twin
 * len|len|len|len projection of its 4-array result. The
 * previous harness echoed the fixture expected field.
 * Messages resolution mirrors the twin: absent/empty ->
 * the twin default orphan fixture.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *classify_tool_call_orphans(const json_t *messages);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_tool_call_orphans");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "messages") : NULL;
        json_t *owned = NULL;
        const json_t *msgs = mv;
        if (!mv || mv->type != JSON_ARRAY || json_len(mv) == 0) {
            owned = json_parse("[{\"role\":\"assistant\",\"tool_calls\":[{\"id\":\"c1\"}]},{\"role\":\"tool\",\"tool_call_id\":\"c9\",\"content\":\"r\"}]", NULL);
            msgs = owned;
        }
        json_t *out = classify_tool_call_orphans(msgs);
        char buf[128];
        if (out && out->type == JSON_ARRAY && json_len(out) == 4) {
            snprintf(buf, sizeof(buf), "%zu|%zu|%zu|%zu",
                     (size_t)json_len(json_get(out, 0)), (size_t)json_len(json_get(out, 1)),
                     (size_t)json_len(json_get(out, 2)), (size_t)json_len(json_get(out, 3)));
        } else {
            snprintf(buf, sizeof(buf), "bad");
        }
        WCUP_VALSTR(buf);
        if (out) json_free(out);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_classify_tool_call_orphans");
    }
    return 0;
}
