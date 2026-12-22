/* gate: fill_empty_non_final_wire_payload
 * Wired harness: calls fill_empty_non_final_wire_payload
 * (agent_runtime_helpers_gaps.c) with is_final=false like the
 * twin, rendering r|bool(content-after). The previous harness
 * echoed the fixture expected field. Message resolution
 * mirrors the twin: absent/empty msg -> the default
 * {"role":"user","content":""} fixture.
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
extern bool fill_empty_non_final_wire_payload(json_t *msg, int is_final);

static int py_truthy(json_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0;
        case JSON_STRING: return (v->str_val && v->str_val[0]) ? 1 : 0;
        default: return v->c.count > 0 ? 1 : 0;
    }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("fill_empty_non_final_wire_payload");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "msg") : NULL;
        json_t *owned = NULL;
        json_t *msg = mv;
        if (!mv || mv->type != JSON_OBJECT || mv->c.count == 0) {
            owned = json_parse("{\"role\":\"user\",\"content\":\"\"}", NULL);
            msg = owned;
        }
        int filled = fill_empty_non_final_wire_payload(msg, 0) ? 1 : 0;
        int has_content = py_truthy(msg ? json_obj_get(msg, "content") : NULL);
        char buf[64];
        snprintf(buf, sizeof(buf), "%s|%s", filled ? "True" : "False", has_content ? "True" : "False");
        WCUP_VALSTR(buf);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("fill_empty_non_final_wire_payload");
    }
    return 0;
}
