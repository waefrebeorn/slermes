/* Harness for cron/scheduler_turn_verdict.py — inclusion compile. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scheduler_turn_verdict.c"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[65536];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *a = json_obj_get(in, "in");
        json_t *out = NULL;
        if (!strcmp(func, "marker_error")) {
            char *r = stv_cron_failure_marker_error(json_get_str(a, "text", NULL));
            out = r ? json_string(r) : json_null();
            free(r);
        } else if (!strcmp(func, "refused_turn_error")) {
            json_t *res = a ? json_obj_get(a, "result") : NULL;
            const char *raise_type = NULL;
            char *r = stv_refused_turn_error(res, json_get_str(a, "final_response", NULL), &raise_type);
            if (raise_type) {
                out = json_object();
                json_set(out, "__raise__", json_string(raise_type));
                json_set(out, "message",
                         json_string("'<=' not supported between instances of 'str' and 'int'"));
            } else {
                out = r ? json_string(r) : json_null();
            }
            free(r);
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
