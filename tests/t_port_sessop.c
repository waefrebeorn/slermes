#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_sessop.h"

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
        if (!strcmp(func, "is_viewer_input")) {
            char *rid = sessop_py_str(json_obj_get(in, "request_id"));
            json_t *payload = json_obj_get(in, "payload");
            size_t n = (payload && payload->type == JSON_OBJECT) ? json_object_size(payload) : 0;
            const char **keys = n ? (const char **)malloc(n * sizeof(char *)) : NULL;
            for (size_t i = 0; i < n; ++i) keys[i] = json_object_get_key_at(payload, i);
            out = json_bool(sessop_is_viewer_input(rid, keys, n) ? 1 : 0);
            free(keys);
            free(rid);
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
