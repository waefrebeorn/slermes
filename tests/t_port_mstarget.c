/* t_port_mstarget.c — differential harness for gate mstarget.
 * Reads {"func":"parse","ref":...} lines, emits {"func":...,"out":[...]|null,
 * ...echoed input keys}. Gate: run_one_oracle.sh mstarget oracle_mstarget.py "" \
 *   "src/plugins/platforms/matrix/send_targets.o lib/libjson/json.o"
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_mstarget.h"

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
        if (!strcmp(func, "parse")) {
            char *room = NULL, *ev = NULL;
            if (mstarget_parse_send_target(json_get_str(in, "ref", ""), &room, &ev)) {
                out = json_array();
                json_append(out, json_string(room));
                json_append(out, json_string(ev));
                free(room); free(ev);
            } else {
                out = json_null();
            }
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
