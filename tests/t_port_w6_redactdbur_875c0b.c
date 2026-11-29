#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w6_redactdbur_875c0b.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}
static json_t *jstr(const char *s) { json_t *j = s ? json_string(s) : json_null(); return j; }
int main(void) {
    char line[32768];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        const char *arg = json_get_str(in, "value", "");
        json_t *out = NULL;
        if (!strcmp(func, "is_userinfo_placeholder")) {
            out = json_number(w6_redactdbur_875c0b_is_userinfo_placeholder(arg) ? 1 : 0);
        } else if (!strcmp(func, "is_template_value")) {
            out = json_number(w6_redactdbur_875c0b_is_template_value(arg) ? 1 : 0);
        } else if (!strcmp(func, "mask_query_params")) {
            char *s = w6_redactdbur_875c0b_mask_query_params(arg);
            out = jstr(s); free(s);
        } else if (!strcmp(func, "redact")) {
            char *s = w6_redactdbur_875c0b_redact_db_url_query_passwords(arg);
            out = jstr(s); free(s);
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
