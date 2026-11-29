#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w15_sessionwor_7524ea.h"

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
        if (!strcmp(func, "container_path")) {
            out = w15_sessionwor_7524ea_is_container_path(json_get_str(in, "raw", ""));
        } else if (!strcmp(func, "valid_generation")) {
            out = w15_sessionwor_7524ea_workdir_valid_generation(json_obj_get(in, "generation"));
        } else if (!strcmp(func, "policy_backend")) {
            out = w15_sessionwor_7524ea_policy_backend(json_obj_get(in, "policy"));
        } else if (!strcmp(func, "session_source")) {
            out = w15_sessionwor_7524ea_session_source(json_obj_get(in, "session"),
                        json_get_str(in, "fallback", "local"));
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
