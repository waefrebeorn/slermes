#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w9_browseruse_e47d68.h"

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
        if (!strcmp(func, "harness_command")) {
            out = w9_browseruse_e47d68_harness_command(json_obj_get(in, "cmd"), json_get_str(in, "activate", "never"),
                                      json_get_str(in, "this_file", ""));
        } else if (!strcmp(func, "activation")) {
            out = json_bool(w9_browseruse_e47d68_activation(json_get_str(in, "mode", "never"),
                                           json_get_bool(in, "is_cloud", false) ? 1 : 0) ? true : false);
        } else if (!strcmp(func, "is_harness_helper")) {
            out = json_bool(w9_browseruse_e47d68_is_harness_helper(json_get_str(in, "module", ""),
                                                  json_get_bool(in, "callable", false) ? 1 : 0) ? true : false);
        } else if (!strcmp(func, "constants")) {
            out = w9_browseruse_e47d68_constants();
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
