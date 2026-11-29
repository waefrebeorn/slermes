/* t_port_w18_gatewayres_408385.c — JSON-lines harness for gateway_restart_env.c */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w18_gatewayres_408385.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

static const char *opt_str(const json_t *in, const char *key) {
    const json_t *v = json_obj_get(in, key);
    return v && v->type == JSON_STRING ? v->str_val : NULL;
}

int main(void) {
    char line[32768];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        json_t *in, *out;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "argv_profile_home")) {
            out = w18_gatewayres_408385_argv_profile_home(json_obj_get(in, "argv"),
                                                           opt_str(in, "resolved_home"));
        } else if (!strcmp(func, "launch_bot_token_names")) {
            out = w18_gatewayres_408385_launch_bot_token_names(json_obj_get(in, "supplied"),
                                                               json_obj_get(in, "adapter_secrets"),
                                                               json_get_bool(in, "supervised", 0) ? 1 : 0);
        } else if (!strcmp(func, "host_watcher_env")) {
            out = w18_gatewayres_408385_host_watcher_env(json_obj_get(in, "env"));
        } else {
            out = json_null();
        }
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(in); ++i) {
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
