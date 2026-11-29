#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_imgcatalog.h"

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
        if (!strcmp(func, "default_model")) {
            char *v = imgcatalog_default_model();
            out = json_string(v ? v : ""); free(v);
        } else if (!strcmp(func, "default_aspect_ratio")) {
            char *v = imgcatalog_default_aspect_ratio();
            out = json_string(v ? v : ""); free(v);
        } else if (!strcmp(func, "valid_aspect_ratios")) {
            out = imgcatalog_valid_aspect_ratios(); /* replaced below */
        } else if (!strcmp(func, "upscaler")) {
            out = imgcatalog_upscaler();
        } else if (!strcmp(func, "model_field")) {
            out = imgcatalog_model_field(json_get_str(in, "key", ""), json_get_str(in, "field", ""));
        } else if (!strcmp(func, "model_keys")) {
            out = imgcatalog_model_keys();
        } else if (!strcmp(func, "build_entry")) {
            out = imgcatalog_build_entry(json_obj_get(in, "params"));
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
