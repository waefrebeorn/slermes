/* Harness for agent/turn_tool_tally.py — inclusion compile.
 *
 * Each case seeds the agent (a JSON object; `_turn_tool_tally` present or absent) and optionally the call state, then
 * observes the tally AFTER the call, which is the module's entire observable contract.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "turn_tool_tally.c"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[262144];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        /* The module mutates the agent IN PLACE, so the echoed `in` must be a pre-call snapshot: otherwise the oracle
           sees a tally that already carries this call's increment and books it twice (measured: 8 spurious diffs). */
        json_t *raw = json_copy(in);
        const char *func = json_get_str(in, "func", "");
        json_t *a = json_obj_get(in, "in");
        json_t *agent = a ? json_obj_get(a, "agent") : NULL;
        json_t *out = json_object();
        if (!strcmp(func, "reset")) {
            json_t *t = ttt_reset(agent);
            json_set(out, "tally", t ? json_copy(t) : json_null());
        } else if (!strcmp(func, "count_attempt")) {
            json_t *t = ttt_count_attempt(agent);
            json_set(out, "tally", t ? json_copy(t) : json_null());
        } else if (!strcmp(func, "export")) {
            json_t *res = a ? json_obj_get(a, "result") : NULL;
            ttt_export(agent, res);
            json_t *t = ttt_tally_of(agent);
            json_set(out, "result", res ? json_copy(res) : json_null());
            json_set(out, "tally", t ? json_copy(t) : json_null());
        } else if (!strcmp(func, "guard_refused")) {
            json_t *res = a ? json_obj_get(a, "result") : NULL;
            json_set(out, "guard", json_bool(ttt_guard_refused(json_get_str(a, "name", NULL), res)));
        } else if (!strcmp(func, "tracked_step")) {
            json_t *state = a ? json_obj_get(a, "state") : NULL;
            json_t *t = ttt_tracked_step(agent, json_get_str(a, "function_name", NULL), state);
            json_set(out, "tally", t ? json_copy(t) : json_null());
            json_set(out, "blocked", json_bool(state && json_obj_get(state, "blocked") &&
                                               json_obj_get(state, "blocked")->type == JSON_BOOL &&
                                               json_obj_get(state, "blocked")->bool_val));
        } else {
            json_free(out);
            out = json_string("UNKNOWN_FUNC");
        }
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(raw); i++) {
            const char *k = json_object_get_key_at(raw, i);
            if (!k || !strcmp(k, "func") || !strcmp(k, "out")) continue;
            fputs(",", stdout);
            emit_key(k, json_object_get_at(raw, i));
        }
        fputs("}\n", stdout);
        fflush(stdout);
        json_free(out);
        json_free(in);
        json_free(raw);
    }
    return 0;
}
