#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w14_delegation_58ac47.h"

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
        int force = json_get_bool(in, "force", true) ? 1 : 0;
        json_t *out = NULL;
        if (!strcmp(func, "text")) {
            out = w14_delegation_58ac47_redact_child_text(json_obj_get(in, "text"), force);
        } else if (!strcmp(func, "value")) {
            out = w14_delegation_58ac47_redact_child_value(json_obj_get(in, "value"), force);
        } else if (!strcmp(func, "result")) {
            out = w14_delegation_58ac47_redact_child_result(json_obj_get(in, "result"), json_obj_get(in, "output_schema"), force);
        } else if (!strcmp(func, "event")) {
            out = w14_delegation_58ac47_redact_completion_event(json_obj_get(in, "event"), force);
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
