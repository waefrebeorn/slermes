/* JSON-lines harness for the w24_authextern_606ea5 gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w24_authextern_606ea5.h"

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
        if (!strcmp(func, "command")) {
            out = w24_authextern_606ea5_command(json_obj_get(in, "env_vars"),
                                                json_obj_get(in, "env"),
                                                json_obj_get(in, "process_command"));
        } else if (!strcmp(func, "lookup")) {
            out = w24_authextern_606ea5_lookup(json_obj_get(in, "command"),
                                               json_obj_get(in, "cwd"),
                                               json_obj_get(in, "home"),
                                               json_obj_get(in, "env"));
        } else if (!strcmp(func, "launch_env_names")) {
            out = w24_authextern_606ea5_launch_env_names(json_obj_get(in, "profiles"));
        } else if (!strcmp(func, "denylist")) {
            out = w24_authextern_606ea5_denylist(json_obj_get(in, "profiles"),
                                                 json_obj_get(in, "launch_env"));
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
