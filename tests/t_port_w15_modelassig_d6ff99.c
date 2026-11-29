#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w15_modelassig_d6ff99.h"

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
        if (!strcmp(func, "same_endpoint")) {
            out = w15_modelassig_d6ff99_same_endpoint(json_obj_get(in, "a"),
                                                       json_obj_get(in, "b"));
        } else if (!strcmp(func, "explicit_endpoint")) {
            out = w15_modelassig_d6ff99_is_explicit_custom_endpoint(
                        json_obj_get(in, "provider"), json_obj_get(in, "base_url"));
        } else if (!strcmp(func, "entry_elsewhere")) {
            out = w15_modelassig_d6ff99_entry_points_elsewhere(
                        json_obj_get(in, "entry"), json_obj_get(in, "base_url"));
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
