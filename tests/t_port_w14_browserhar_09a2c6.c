#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w14_browserhar_09a2c6.h"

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
        if (!strcmp(func, "identity")) {
            out = w14_browserhar_09a2c6_daemon_identity(json_obj_get(in, "env"));
        } else if (!strcmp(func, "daemon_env")) {
            out = w14_browserhar_09a2c6_daemon_env(json_obj_get(in, "env"), json_obj_get(in, "identity"));
        } else if (!strcmp(func, "budget")) {
            out = w14_browserhar_09a2c6_socket_dir_budget(json_get_str(in, "platform", ""));
        } else if (!strcmp(func, "fits")) {
            out = json_bool(w14_browserhar_09a2c6_fits_socket_budget(json_get_str(in, "resolved_dir", ""),
                                                   json_obj_get(in, "budget")) ? true : false);
        } else if (!strcmp(func, "home")) {
            out = w14_browserhar_09a2c6_harness_home(json_obj_get(in, "env"));
        } else if (!strcmp(func, "pid_file")) {
            out = w14_browserhar_09a2c6_harness_pid_file(json_obj_get(in, "env"), json_get_str(in, "suffix", ".pid"));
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
