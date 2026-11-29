/* t_port_sract.c — oracle harness for session_rules/activity.py. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_sract.h"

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
        char *r = NULL;

        if (!strcmp(func, "bound")) {
            const char *d = json_get_str(in, "description", NULL); /* null -> None */
            r = sract_bound_activity_description(d);
            out = json_string(r ? r : "");
        } else if (!strcmp(func, "normalize")) {
            const char *p = json_get_str(in, "provenance", NULL);
            out = json_string(sract_normalize_activity_provenance(p));
        } else if (!strcmp(func, "max")) {
            out = json_number((double)sract_activity_description_max());
        } else {
            out = json_string("UNKNOWN_FUNC");
        }
        free(r);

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
