/*
 * t_port_audit_bounded.c — differential harness for hermes_cli/dashboard_auth/audit.py::_bounded_value
 * (port: src/cli/port_audit.c::port_audit_bounded_value).
 *
 * The area had an oracle and nothing to drive it, so it sat in the census as ORACLE_ONLY with no way
 * to tell whether the port was wrong or absent.
 *
 * Protocol: one JSON case per line on stdin
 *     {"tag":"bnd","case":"...","in": <any json>}
 * and one record per line on stdout
 *     {"tag":"bnd","case":"...","in": <the same json>,"out":"<the port's bounded value, as json text>"}
 *
 * `out` is a STRING holding the serialized bounded value, which is the shape
 * tests/oracle_audit_bounded.py compares after normalising key order.
 */
#include "hermes_json.h"
#include "port_audit.h"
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
        json_t *payload = json_obj_get(in, "in");
        if (!payload) { json_free(in); continue; }

        json_t *bounded = port_audit_bounded_value(payload);
        char *in_ser = json_dumps(payload, 0);
        char *out_ser = bounded ? json_dumps(bounded, 0) : NULL;

        printf("{\"tag\":\"bnd\",\"case\":");
        emit_json_string(cse);
        printf(",\"in\":%s", in_ser ? in_ser : "null");
        printf(",\"out\":");
        emit_json_string(out_ser ? out_ser : "null");
        printf("}\n");

        free(in_ser);
        free(out_ser);
        json_free(bounded);
        json_free(in);
    }
    free(line);
    return 0;
}
