/* t_port_w18_delegateto_d76c3e.c — harness for src/tools/delegate_tool_resumable.c */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w18_delegateto_d76c3e.h"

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
        if (!strcmp(func, "classify")) {
            out = w18_delegateto_d76c3e_classify(
                json_obj_get(in, "entry"),
                json_get_str(in, "stop_cause", ""),
                json_get_num(in, "now", 0));
        } else if (!strcmp(func, "endpoint_identity")) {
            json_t *bu = json_obj_get(in, "base_url");
            const char *base = (bu && bu->type == JSON_STRING) ? bu->str_val : NULL;
            out = w18_delegateto_d76c3e_endpoint_identity(json_obj_get(in, "provider"), base);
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
