#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "noc_w17_updateflee_94f003.h"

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

        if (!strcmp(func, "describe")) {
            const char *kind = json_get_str(in, "kind", "");
            const char *name = json_get_str(in, "name", "");
            const char *home = json_get_str(in, "home", NULL);
            const char *checkout = json_get_str(in, "checkout", NULL);
            char *s = w17_updateflee_94f003_describe_skipped_runtime(kind, name, home, checkout);
            out = s ? json_string(s) : json_null();
            free(s);
        } else if (!strcmp(func, "scope")) {
            const char *home = json_get_str(in, "home", NULL);
            out = json_bool(w17_updateflee_94f003_home_in_update_scope(home, json_obj_get(in, "scope")));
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
