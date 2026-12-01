/*
 * t_port_approvals_parse_indices.c — differential harness for
 * hermes_cli/approvals_suggest.py:parse_apply_indices
 * (port: src/tools/approval.c:approval_parse_apply_indices).
 *
 * Protocol: one JSON case per line on stdin
 *     {"op":"parse","case":"...","in":{"value":"1,3","total":10}}
 * and one record per line on stdout
 *     {"op":"parse","case":"...","in":{...},"out":[0,2]}
 *
 * `out` is the port's ANSWER, never an accepted one: tests/oracle_approvals_parse_indices.py
 * recomputes it from the live module and compares. The port reports an error as -1, which is
 * Python's ValueError; both print as JSON null so the two sides compare the same shape.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Under test (linked via the full slermes object set). */
int approval_parse_apply_indices(const char *spec, int total, int *out, int max_out);

#define MAX_IDX 4096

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
        const char *spec = jin ? json_get_str(jin, "value", "") : "";
        int total = jin ? (int)json_get_num(jin, "total", 10) : 10;

        int indices[MAX_IDX];
        int r = approval_parse_apply_indices(spec, total, indices, MAX_IDX);

        printf("{");
        printf("\"op\":"); emit_json_string(op);
        printf(",\"case\":"); emit_json_string(cse);
        printf(",\"in\":{\"value\":"); emit_json_string(spec);
        printf(",\"total\":%d}", total);
        printf(",\"out\":");
        if (r < 0) {
            printf("null");
        } else {
            putchar('[');
            for (int j = 0; j < r; j++) {
                if (j) putchar(',');
                printf("%d", indices[j]);
            }
            putchar(']');
        }
        printf("}\n");
        json_free(in);
    }
    free(line);
    return 0;
}
