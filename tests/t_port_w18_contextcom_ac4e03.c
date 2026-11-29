/* t_port_w18_contextcom_ac4e03.c — harness for src/agent/context_compressor_prune.c */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w18_contextcom_ac4e03.h"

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
        if (!strcmp(func, "changed_rows"))
            out = w18_contextcom_ac4e03_changed_rows(json_obj_get(in, "messages"), json_obj_get(in, "pruned"));
        else if (!strcmp(func, "keep_running_turn"))
            out = w18_contextcom_ac4e03_keep_running_turn(json_obj_get(in, "messages"),
                    json_obj_get(in, "pruned"), json_obj_get(in, "turn_start"));
        else if (!strcmp(func, "would_prune"))
            out = w18_contextcom_ac4e03_would_prune(json_obj_get(in, "tokens"), json_obj_get(in, "current"));
        else if (!strcmp(func, "constants"))
            out = w18_contextcom_ac4e03_constants();
        else
            out = json_string("UNKNOWN_FUNC");
        printf("{");
        json_t *jf = json_string(func);
        emit_key("func", jf);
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
        json_free(out); json_free(jf); json_free(in);
    }
    return 0;
}
