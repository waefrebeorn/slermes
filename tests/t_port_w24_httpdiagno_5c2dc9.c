/* JSON-lines harness for the w24_httpdiagno_5c2dc9 gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w24_httpdiagno_5c2dc9.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
    json_free(v);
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
        if (!strcmp(func, "connector_reason")) {
            out = w24_httpdiagno_5c2dc9_connector_reason(json_obj_get(in, "body"));
        } else if (!strcmp(func, "answered_by_proxy")) {
            out = w24_httpdiagno_5c2dc9_answered_by_proxy(json_obj_get(in, "headers"));
        } else if (!strcmp(func, "scrub")) {
            out = w24_httpdiagno_5c2dc9_scrub(json_obj_get(in, "text"),
                                              json_obj_get(in, "secrets"));
        } else if (!strcmp(func, "constants")) {
            out = w24_httpdiagno_5c2dc9_constants();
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
        json_free(in);
    }
    return 0;
}
