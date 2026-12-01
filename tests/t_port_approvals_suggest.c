/*
 * t_port_approvals_suggest.c — differential harness for the pure helpers of
 * hermes_cli/approvals_suggest.py (ports in src/tools/approval.c):
 *     is_unsafe_class(description) -> bool
 *     derive_glob(normalized)      -> str | None
 *
 * Protocol: one JSON case per line on stdin
 *     {"op":"is_unsafe_class","case":"...","in":{"value":"recursive delete"}}
 *     {"op":"derive_glob","case":"...","in":{"value":"git push origin main"}}
 * and one record per line on stdout
 *     {"op":...,"case":...,"in":{...},"out":true|false|"..."|null}
 *
 * `out` is the port's ANSWER: tests/oracle_approvals_suggest.py recomputes it
 * from the live module and compares, so nothing here decides correctness.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Under test (linked via the full slermes object set). */
bool approval_is_unsafe_class(const char *description);
char *approval_derive_glob(const char *normalized);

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

        const char *op = json_get_str(in, "op", "");
        const char *cse = json_get_str(in, "case", "");
        json_t *jin = json_obj_get(in, "in");
        const char *value = jin ? json_get_str(jin, "value", "") : "";

        printf("{");
        printf("\"op\":"); emit_json_string(op);
        printf(",\"case\":"); emit_json_string(cse);
        printf(",\"in\":{\"value\":"); emit_json_string(value);
        printf("},\"out\":");
        if (strcmp(op, "is_unsafe_class") == 0) {
            printf("%s", approval_is_unsafe_class(value) ? "true" : "false");
        } else if (strcmp(op, "derive_glob") == 0) {
            char *g = approval_derive_glob(value);
            emit_json_string(g);
            free(g);
        } else {
            printf("\"UNKNOWN_OP\"");
        }
        printf("}\n");
        json_free(in);
    }
    free(line);
    return 0;
}
