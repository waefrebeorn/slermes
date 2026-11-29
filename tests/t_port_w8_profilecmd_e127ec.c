#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w8_profilecmd_e127ec.h"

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
        if (!strcmp(func, "confirm")) {
            out = json_bool(w8_profilecmd_e127ec_confirm(json_get_str(in, "answer", "")) != 0);
        } else if (!strcmp(func, "is_active")) {
            out = json_bool(w8_profilecmd_e127ec_is_active(
                json_get_str(in, "name", ""), json_get_bool(in, "is_default", false),
                json_get_str(in, "active", "")) != 0);
        } else if (!strcmp(func, "action_keys")) {
            out = w8_profilecmd_e127ec_action_keys();
        } else if (!strcmp(func, "has_action")) {
            out = json_bool(w8_profilecmd_e127ec_has_action(json_get_str(in, "action", "")) != 0);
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
