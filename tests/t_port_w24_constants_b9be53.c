/* JSON-lines harness for the w24_constants_b9be53 gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w24_constants_b9be53.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[262144];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        json_t *in, *out;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "clamp_scale")) {
            out = w24_constants_b9be53_clamp_scale(json_obj_get(in, "scale"));
        } else if (!strcmp(func, "cols_for_scale")) {
            out = w24_constants_b9be53_cols_for_scale(json_obj_get(in, "scale"));
        } else if (!strcmp(func, "resolve_cols")) {
            out = w24_constants_b9be53_resolve_cols(json_obj_get(in, "scale"),
                                                   json_obj_get(in, "unicode_cols"));
        } else if (!strcmp(func, "state_aliases_for")) {
            out = w24_constants_b9be53_state_aliases_for(json_obj_get(in, "state"));
        } else if (!strcmp(func, "state_rows_for_grid")) {
            out = w24_constants_b9be53_state_rows_for_grid(json_obj_get(in, "row_count"));
        } else if (!strcmp(func, "state_row_index")) {
            out = w24_constants_b9be53_state_row_index(json_obj_get(in, "state"),
                                                       json_obj_get(in, "row_count"));
        } else if (!strcmp(func, "constants")) {
            out = w24_constants_b9be53_constants();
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
