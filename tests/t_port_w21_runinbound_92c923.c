/* JSON-lines harness for the w21_runinbound_92c923 gate (unauthorized inbound copy).
 * One request object per stdin line; one response object per line carrying the
 * computed "out" plus every input key echoed back. Missing keys never crash. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w21_runinbound_92c923.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

static const char *str_or(json_t *in, const char *key, const char *def) {
    return json_get_str(in, key, def);
}

int main(void) {
    char line[65536];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        json_t *in, *out = NULL;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "profile_arg")) {
            char *s = w21_runinbound_92c923_profile_arg(json_obj_get(in, "profile"));
            out = json_string(s ? s : "");
            free(s);
        } else if (!strcmp(func, "code_reply")) {
            char *s = w21_runinbound_92c923_code_reply(str_or(in, "platform", ""),
                                                       str_or(in, "code", ""),
                                                       str_or(in, "profile_arg", ""));
            out = json_string(s ? s : "");
            free(s);
        } else if (!strcmp(func, "rate_limited")) {
            char *s = w21_runinbound_92c923_rate_limited();
            out = json_string(s ? s : "");
            free(s);
        } else if (!strcmp(func, "owner_hint")) {
            char *s = w21_runinbound_92c923_owner_hint(str_or(in, "platform", ""),
                                                       str_or(in, "user_id", ""),
                                                       str_or(in, "user_name", ""),
                                                       str_or(in, "hermes_home", ""));
            out = json_string(s ? s : "");
            free(s);
        } else if (!strcmp(func, "allowlist_env")) {
            const char *e = w21_runinbound_92c923_allowlist_env(str_or(in, "platform", ""));
            out = e ? json_string(e) : json_null();
        } else if (!strcmp(func, "first_time")) {
            out = w21_runinbound_92c923_first_time(json_obj_get(in, "state"),
                                                   str_or(in, "platform", ""),
                                                   json_obj_get(in, "user_id"),
                                                   json_get_num(in, "max_seen", 2048));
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
