#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w8_approvalact_58fb2a.h"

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
        int admitted = json_get_bool(in, "admitted", true) ? 1 : 0;
        if (!strcmp(func, "may_answer")) {
            out = json_bool(approvalact_may_answer(
                json_obj_get(in, "authority"), json_get_str(in, "actor_id", NULL),
                json_obj_get(in, "admin_ids"), json_obj_get(in, "extra"),
                json_obj_get(in, "commands"), admitted));
        } else if (!strcmp(func, "refusal")) {
            char *r = approvalact_refusal(
                json_obj_get(in, "authority"), json_get_str(in, "actor_id", NULL),
                json_obj_get(in, "admin_ids"), json_obj_get(in, "extra"),
                json_obj_get(in, "commands"), admitted);
            out = r ? json_string(r) : json_null();
            free(r);
        } else if (!strcmp(func, "commands")) {
            out = approvalact_commands(json_get_str(in, "choice", NULL));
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
