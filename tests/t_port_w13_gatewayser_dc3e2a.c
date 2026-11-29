#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w13_gatewayser_dc3e2a.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}
int main(void) {
    char line[65536];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *out = NULL;
        if (!strcmp(func, "tools_changed")) {
            char *s = w13_gatewayser_dc3e2a_tools_changed_notice(json_obj_get(in, "payload"));
            out = json_string(s ? s : ""); free(s);
        } else if (!strcmp(func, "bypass")) {
            out = w13_gatewayser_dc3e2a_bypass_route(
                json_get_str(in, "model", ""), json_get_str(in, "imodel", ""),
                json_get_str(in, "provider", ""));
        } else if (!strcmp(func, "slash")) {
            char *s = w13_gatewayser_dc3e2a_slash_command(
                json_get_str(in, "text", ""), json_obj_get(in, "commands"),
                json_obj_get(in, "routes"));
            out = s ? json_string(s) : json_null();
            free(s);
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
