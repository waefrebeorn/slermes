#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w19_onepasswor_6beff4.h"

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
        if (!strcmp(func, "all_origins")) {
            out = w19_onepasswor_6beff4_all_origins(json_obj_get(in, "urls"));
        } else if (!strcmp(func, "web_origins")) {
            out = w19_onepasswor_6beff4_web_origins(json_obj_get(in, "origins"));
        } else if (!strcmp(func, "item_selector")) {
            out = w19_onepasswor_6beff4_item_selector(
                json_get_str(in, "prefix", "op:"), json_get_str(in, "handle", ""),
                json_obj_get(in, "item_vaults"), json_obj_get(in, "listed_vaults"));
        } else if (!strcmp(func, "env")) {
            out = w19_onepasswor_6beff4_env(
                json_obj_get(in, "cfg"), json_get_str(in, "service_token", ""),
                json_get_str(in, "session_token", ""),
                json_obj_get(in, "environ"), json_obj_get(in, "secrets"));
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
