#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w19_bindings_fe89c1.h"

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
        if (!strcmp(func, "new_receipt")) {
            out = w19_bindings_fe89c1_new_receipt(json_obj_get(in, "binding"));
        } else if (!strcmp(func, "api_binding")) {
            out = w19_bindings_fe89c1_api_binding(json_obj_get(in, "receipt"));
        } else if (!strcmp(func, "binding_marks")) {
            out = w19_bindings_fe89c1_binding_marks(json_obj_get(in, "policy"),
                                                    json_obj_get(in, "legacy"),
                                                    json_obj_get(in, "owner"));
        } else if (!strcmp(func, "handoff_head")) {
            out = w19_bindings_fe89c1_handoff_head(json_obj_get(in, "owner"),
                                                   json_obj_get(in, "head"));
        } else if (!strcmp(func, "legacy_adoption_scan")) {
            out = w19_bindings_fe89c1_legacy_adoption_scan(json_obj_get(in, "ids"),
                                                           json_obj_get(in, "marked"));
        } else if (!strcmp(func, "lineages")) {
            out = w19_bindings_fe89c1_lineages(json_obj_get(in, "found"));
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
