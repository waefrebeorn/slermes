#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w18_maininstal_b04279.h"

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
        if (!strcmp(func, "npm_path")) {
            out = json_bool(maininstal_is_windows_npm_path(json_get_str(in, "npm_path", "")) ? 1 : 0);
        } else if (!strcmp(func, "stamp")) {
            out = maininstal_quarantine_stamp_ms(json_get_str(in, "name", ""));
        } else if (!strcmp(func, "branch")) {
            json_t *bv = json_obj_get(in, "branch");
            const char *branch = (bv && bv->type == JSON_STRING) ? bv->str_val : NULL;
            char *s = maininstal_resolve_update_branch(branch);
            out = json_string(s ? s : "main");
            free(s);
        } else if (!strcmp(func, "filter")) {
            out = maininstal_filter_pending_shim_renames(json_obj_get(in, "entries"),
                                                        json_obj_get(in, "shims"));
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
