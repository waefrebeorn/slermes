#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w5_hermesscope_980e36.h"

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
        const char *tenant = json_get_str(in, "tenant", "");
        const char *agent = json_get_str(in, "agent", "");
        json_t *out = NULL;

        if (!strcmp(func, "principal")) {
            out = json_number(hermesscope_principal_ok(json_obj_get(in, "v")));
        } else if (!strcmp(func, "system")) {
            out = json_number(hermesscope_system_ok(json_obj_get(in, "v")));
        } else if (!strcmp(func, "group")) {
            out = json_number(hermesscope_group_ok(json_obj_get(in, "v")));
        } else if (!strcmp(func, "fence")) {
            out = json_number(hermesscope_fence_ok(json_obj_get(in, "epoch"),
                                                   json_obj_get(in, "generation")));
        } else if (!strcmp(func, "is_local")) {
            out = json_number(hermesscope_is_local(tenant));
        } else if (!strcmp(func, "home")) {
            char *s = hermesscope_home(tenant, agent);
            out = s ? json_string(s) : json_null();
            free(s);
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
