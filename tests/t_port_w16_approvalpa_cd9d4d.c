#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w16_approvalpa_cd9d4d.h"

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
        if (!strcmp(func, "substitution_depth")) {
            out = w16_approvalpa_cd9d4d_substitution_depth(json_get_str(in, "command", ""));
        } else if (!strcmp(func, "scan_shell")) {
            out = w16_approvalpa_cd9d4d_scan_shell(json_obj_get(in, "opts"));
        } else if (!strcmp(func, "dollar_paren_end")) {
            out = w16_approvalpa_cd9d4d_dollar_paren_end(json_get_str(in, "command", ""),
                    (long long)json_get_num(in, "start", 0));
        } else if (!strcmp(func, "backtick_end")) {
            out = w16_approvalpa_cd9d4d_backtick_end(json_get_str(in, "command", ""),
                    (long long)json_get_num(in, "start", 0));
        } else if (!strcmp(func, "heredoc_bodies")) {
            out = w16_approvalpa_cd9d4d_heredoc_bodies(json_get_str(in, "command", ""),
                    (long long)json_get_num(in, "newline", 0), json_obj_get(in, "pending"));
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
