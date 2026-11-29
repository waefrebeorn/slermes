/* JSON-lines harness for the w26_methodsses_f994df gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back.
 *
 * The RPC session, its agent object, its queues and the compute-host supervisor
 * are the seams: "session" stands in for all of them, so what is compared is the
 * handler's branch tree over values.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w26_methodsses_f994df.h"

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
        json_t *in, *out;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "correction")) {
            out = w26_methodsses_f994df_correction(json_get_str(in, "verb", "steer"),
                                                   json_obj_get(in, "params"),
                                                   json_obj_get(in, "session"));
        } else if (!strcmp(func, "interrupt")) {
            out = w26_methodsses_f994df_interrupt(json_obj_get(in, "params"),
                                                  json_obj_get(in, "session"));
        } else if (!strcmp(func, "constants")) {
            out = w26_methodsses_f994df_constants();
        } else {
            out = json_string("UNKNOWN_FUNC");
        }
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(in); i++) {
            const char *k = json_object_get_key_at(in, i);
            if (!k || !strcmp(k, "func") || !strcmp(k, "out")) continue;
            fputs(",", stdout);
            emit_key(k, json_copy(json_object_get_at(in, i)));
        }
        fputs("}\n", stdout);
        fflush(stdout);
        json_free(out);
        json_free(in);
    }
    return 0;
}
