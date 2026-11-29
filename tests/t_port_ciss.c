/* t_port_ciss.c — ciss gate harness (hermes_cli/config_issues.py). */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_ciss.h"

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

        if (!strcmp(func, "_issue")) {
            ciss_issue_list_t list;
            ciss_issue_list_init(&list);
            json_t *calls = json_obj_get(in, "calls");
            if (calls && calls->type == JSON_ARRAY) {
                for (size_t i = 0; i < json_len(calls); i++) {
                    json_t *c = json_get(calls, i);
                    if (!c || c->type != JSON_OBJECT) continue;
                    ciss_issue(&list,
                               json_get_str(c, "severity", ""),
                               json_get_str(c, "message", ""),
                               json_get_str(c, "hint", ""));
                }
            }
            out = json_array();
            for (size_t i = 0; i < list.count; i++) {
                json_t *o = json_object();
                json_set(o, "severity", json_string(list.items[i].severity ? list.items[i].severity : ""));
                json_set(o, "message", json_string(list.items[i].message ? list.items[i].message : ""));
                json_set(o, "hint", json_string(list.items[i].hint ? list.items[i].hint : ""));
                json_append(out, o);
            }
            ciss_issue_list_free(&list);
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
