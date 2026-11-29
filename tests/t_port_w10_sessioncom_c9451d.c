#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "noc_w10_sessioncom_c9451d.h"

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
        if (!strcmp(func, "first_word")) {
            out = w10_sessioncom_c9451d_first_word(json_get_str(in, "arg", ""));
        } else if (!strcmp(func, "first_token")) {
            out = w10_sessioncom_c9451d_first_token(json_get_str(in, "arg", ""));
        } else if (!strcmp(func, "command_verdict")) {
            out = w10_sessioncom_c9451d_command_verdict(json_get_str(in, "name", ""), json_get_str(in, "arg", ""));
        } else if (!strcmp(func, "refusal_hint")) {
            out = w10_sessioncom_c9451d_refusal_hint(json_get_str(in, "name", ""));
        } else if (!strcmp(func, "text")) {
            out = w10_sessioncom_c9451d_text(json_obj_get(in, "output"));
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
