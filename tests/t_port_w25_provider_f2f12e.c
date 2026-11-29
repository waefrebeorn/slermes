/* JSON-lines harness for the w25_provider_f2f12e gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w25_provider_f2f12e.h"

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
        if (!strcmp(func, "resolve_search_mode")) {
            out = w25_provider_f2f12e_resolve_search_mode(in);
        } else if (!strcmp(func, "search_plan")) {
            out = w25_provider_f2f12e_search_plan(in);
        } else if (!strcmp(func, "search_hits")) {
            out = w25_provider_f2f12e_search_hits(in);
        } else if (!strcmp(func, "constants")) {
            out = w25_provider_f2f12e_constants();
        } else {
            out = json_string("UNKNOWN_FUNC");
        }
        printf("{");
        { json_t *f = json_string(func); emit_key("func", f); json_free(f); }
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(in); i++) {
            const char *k = json_object_get_key_at(in, i);
            if (!k || !strcmp(k, "func") || !strcmp(k, "out")) continue;
            fputs(",", stdout);
            emit_key(k, json_object_get_at(in, i));
        }
        fputs("}\n", stdout);
        fflush(stdout);
        json_free(out);
        json_free(in);
    }
    return 0;
}
