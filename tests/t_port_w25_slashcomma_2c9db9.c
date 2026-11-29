/* JSON-lines harness for the w25_slashcomma_2c9db9 gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w25_slashcomma_2c9db9.h"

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
        if (!strcmp(func, "parse_branch_args")) {
            out = w25_slashcomma_2c9db9_parse_branch_args(json_obj_get(in, "raw"));
        } else if (!strcmp(func, "branch_thread_parent")) {
            out = w25_slashcomma_2c9db9_branch_thread_parent(json_obj_get(in, "source"));
        } else if (!strcmp(func, "branch_dest_source")) {
            out = w25_slashcomma_2c9db9_branch_dest_source(json_obj_get(in, "source"),
                                                           json_obj_get(in, "parent_id"),
                                                           json_obj_get(in, "thread_id"),
                                                           json_obj_get(in, "title"));
        } else if (!strcmp(func, "format_thread_ref")) {
            out = w25_slashcomma_2c9db9_format_thread_ref(json_obj_get(in, "platform"),
                                                          json_obj_get(in, "thread_id"));
        } else if (!strcmp(func, "constants")) {
            out = w25_slashcomma_2c9db9_constants();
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
