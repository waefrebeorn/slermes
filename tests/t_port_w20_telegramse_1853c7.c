/* JSON-lines harness for the w20_telegramse_1853c7 gate.
 * One request object per stdin line; one response object per line carrying the
 * computed "out" plus every input key echoed back. Missing keys never crash. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w20_telegramse_1853c7.h"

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
        json_t *in, *out = NULL;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "finalize")) {
            out = w20_telegramse_1853c7_finalize(json_obj_get(in, "result"),
                                                 json_obj_get(in, "adapter"));
        } else if (!strcmp(func, "mark_recovered")) {
            out = w20_telegramse_1853c7_mark_recovered(json_obj_get(in, "adapter"));
        } else if (!strcmp(func, "schedule_sweep")) {
            out = w20_telegramse_1853c7_schedule_sweep(json_obj_get(in, "adapter"));
        } else if (!strcmp(func, "sweep_loop")) {
            out = w20_telegramse_1853c7_sweep_loop(json_obj_get(in, "adapter"),
                                                   json_obj_get(in, "delivered"),
                                                   json_obj_get(in, "rerun_after"));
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
