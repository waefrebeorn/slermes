#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w18_sessionman_98782b.h"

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
        if (!strcmp(func, "continuation_path")) {
            out = w18_sessionman_98782b_continuation_path(
                json_obj_get(in, "store"), json_get_str(in, "start", ""),
                json_get_str(in, "tip", ""));
        } else if (!strcmp(func, "compression_ancestors")) {
            out = w18_sessionman_98782b_compression_ancestors(
                json_obj_get(in, "store"), json_get_str(in, "session_id", ""));
        } else if (!strcmp(func, "with_stop_cause")) {
            out = w18_sessionman_98782b_with_stop_cause(
                json_obj_get(in, "accepted"), json_obj_get(in, "worker"));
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
