#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w14_delegation_58ac47.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

/* Strong override of the validate_output seam: the case's `validate_output` script is {"valid": bool,
   "errors": [...]}, absent means "no verdict available" (-1) exactly like the weak default. */
static int g_valid = -1;
static const json_t *g_errors = NULL;

int w14_delegation_58ac47_validate_output(const char *summary, const json_t *schema, json_t **errors) {
    (void)summary; (void)schema;
    if (g_valid < 0) { if (errors) *errors = NULL; return -1; }
    if (!g_valid && errors && g_errors && g_errors->type == JSON_ARRAY)
        *errors = json_copy(g_errors);
    else if (errors)
        *errors = NULL;
    return g_valid;
}

int main(void) {
    char line[32768];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *vo = json_obj_get(in, "validate_output");
        g_valid = -1; g_errors = NULL;
        if (vo && vo->type == JSON_OBJECT) {
            g_valid = json_get_bool(vo, "valid", false) ? 1 : 0;
            g_errors = json_obj_get(vo, "errors");
        }
        int force = json_get_bool(in, "force", true) ? 1 : 0;
        json_t *out = NULL;
        if (!strcmp(func, "text")) {
            out = w14_delegation_58ac47_redact_child_text(json_obj_get(in, "text"), force);
        } else if (!strcmp(func, "value")) {
            out = w14_delegation_58ac47_redact_child_value(json_obj_get(in, "value"), force);
        } else if (!strcmp(func, "result")) {
            out = w14_delegation_58ac47_redact_child_result(json_obj_get(in, "result"), json_obj_get(in, "output_schema"), force);
        } else if (!strcmp(func, "event")) {
            out = w14_delegation_58ac47_redact_completion_event(json_obj_get(in, "event"), force);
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
