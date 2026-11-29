#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w9_ttstoolplu_c91bc9.h"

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
        if (!strcmp(func, "route_key")) {
            out = w9_ttstoolplu_c91bc9_route_key(json_get_str(in, "provider", ""), json_obj_get(in, "builtins"),
                                json_get_str(in, "nous", "nous"),
                                json_get_bool(in, "has_command", false) ? 1 : 0);
        } else if (!strcmp(func, "voice_kwargs")) {
            out = w9_ttstoolplu_c91bc9_voice_kwargs(json_obj_get(in, "config"));
        } else if (!strcmp(func, "voice_compatible")) {
            out = json_bool(w9_ttstoolplu_c91bc9_voice_compatible(json_get_str(in, "provider", ""), json_obj_get(in, "builtins"),
                                                  json_get_bool(in, "available", false) ? 1 : 0) ? true : false);
        } else if (!strcmp(func, "is_available")) {
            out = json_bool(w9_ttstoolplu_c91bc9_is_available(json_get_str(in, "provider", ""),
                                             json_get_bool(in, "available", false) ? 1 : 0) ? true : false);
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
