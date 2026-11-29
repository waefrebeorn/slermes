/* t_port_w8_turnapireq_cc50be.c — harness for agent/turn_api_request.py port.
 * Echoes every non-"func" input key; out holds the ported function result. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w8_turnapireq_cc50be.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[32768];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *out = NULL;
        if (!strcmp(func, "set_extra_header")) {
            out = w8_turnapireq_cc50be_set_extra_header(
                json_obj_get(in, "api_kwargs"), json_get_str(in, "key", ""),
                json_obj_get(in, "value"));
        } else if (!strcmp(func, "apply_headers")) {
            out = w8_turnapireq_cc50be_apply_user_turn_request_headers(
                json_obj_get(in, "agent"), json_obj_get(in, "api_kwargs"),
                json_obj_get(in, "request_headers"));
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
