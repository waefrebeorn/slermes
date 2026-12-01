/*
 * t_port_callbacks_skip.c — differential harness for hermes_cli/callbacks.py::_skipped
 * (port: src/cli/port_callbacks.c::cb_skipped).
 *
 * The area had an oracle and nothing to drive it. The port builds a fixed result dict:
 * {"success": true, "reason": reason, "stored_as": var_name, "validated": false,
 *  "skipped": true, "message": message}.
 *
 * Protocol: one JSON case per line on stdin
 *     {"tag":"skip","case":"...","var":"X","reason":"...","msg":"..."}
 * and one record per line on stdout
 *     {"tag":"skip","case":"...","out":"<the result dict, as json text>"}
 *
 * `out` is a STRING; tests/oracle_callbacks_skip.py normalises key order before comparing.
 */
#include "hermes_json.h"
#include "port_callbacks.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit_json_string(const char *s)
{
    if (!s) { printf("null"); return; }
    putchar('"');
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        switch (c) {
            case '"':  printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\n': printf("\\n"); break;
            case '\r': printf("\\r"); break;
            case '\t': printf("\\t"); break;
            default:
                if (c < 0x20) printf("\\u%04x", c);
                else putchar((int)c);
        }
    }
    putchar('"');
}

int main(void)
{
    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while ((n = getline(&line, &cap, stdin)) != -1) {
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = '\0';
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;

        const char *cse = json_get_str(in, "case", "");
        const char *var = json_get_str(in, "var", "");
        const char *reason = json_get_str(in, "reason", "");
        const char *msg = json_get_str(in, "msg", "");

        json_t *res = cb_skipped(var, reason, msg);
        char *ser = res ? json_dumps(res, 0) : NULL;

        /* The oracle re-drives the live function from the SAME line, so it needs the
           inputs echoed next to the answer (it indexes c["var"], c["reason"], c["msg"]). */
        printf("{\"tag\":\"skip\",\"case\":");
        emit_json_string(cse);
        printf(",\"var\":");
        emit_json_string(var);
        printf(",\"reason\":");
        emit_json_string(reason);
        printf(",\"msg\":");
        emit_json_string(msg);
        printf(",\"out\":");
        emit_json_string(ser ? ser : "null");
        printf("}\n");

        free(ser);
        json_free(res);
        json_free(in);
    }
    free(line);
    return 0;
}
