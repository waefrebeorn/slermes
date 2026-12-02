/*
 * t_port_file_lint.c — differential harness for the JSON half of the file_lint
 * module (src/tools/file_lint.c, file_lint_json).
 *
 * WHY ONLY JSON. This area used to drive four linters and normalise every
 * answer to {valid, err-as-a-presence-flag}, because the three other backends'
 * error TEXT cannot be compared against the reference:
 *   - yaml: tools/file_operations_lint.py:_lint_yaml_inproc returns
 *     (True, "__SKIP__") as soon as ruamel.yaml is missing, and the gate
 *     interpreter has no ruamel, so there is no live reference answer to
 *     compare at all;
 *   - toml/python: both run through backends (tomllib, ast.parse) whose message
 *     formatting is their own; reproducing it is a different port, not this
 *     one, and folding it in here only hid that no error text was measured.
 * JSON, by contrast, is json.loads: `JSONDecodeError: <msg> (line L, column C)`
 * is a pure function of the document, so the error TEXT is comparable and is
 * compared exactly. yaml/toml/python keep their own gates.
 *
 * INPUT  stdin, or argv[1], one case per line: {"in": "<content>"}.
 *        <content> may contain newlines, control characters and non-ASCII;
 *        they arrive JSON-escaped, so a case is always one physical line.
 * OUTPUT one line per case, in order:
 *        {"i": n, "valid": true|false, "err": "<error text as the port returned it>"}
 *
 * Strings are emitted as pure ASCII (\uXXXX for anything outside 0x20..0x7e):
 * this box's console is cp1252, and a raw non-ASCII byte in the harness's
 * stdout used to kill the oracle while it printed its own verdict.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libjson/json.h"
#include "file_lint.h"

static char *read_all(FILE *f)
{
    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += n;
        if (len + 1 >= cap) {
            char *grow = realloc(buf, cap * 2);
            if (!grow) { free(buf); return NULL; }
            buf = grow;
            cap *= 2;
        }
    }
    buf[len] = '\0';
    return buf;
}

/* One UTF-8 sequence -> code point. Returns the number of bytes consumed (>=1). */
static size_t utf8_next(const unsigned char *p, unsigned int *out)
{
    if (p[0] < 0x80) { *out = p[0]; return 1; }
    if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
        *out = ((unsigned int)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
        return 2;
    }
    if ((p[0] & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
        *out = ((unsigned int)(p[0] & 0x0F) << 12) | ((unsigned int)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        return 3;
    }
    if ((p[0] & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
        *out = ((unsigned int)(p[0] & 0x07) << 18) | ((unsigned int)(p[1] & 0x3F) << 12) |
               ((unsigned int)(p[2] & 0x3F) << 6) | (p[3] & 0x3F);
        return 4;
    }
    *out = p[0];   /* lone byte: emit it as its own code point */
    return 1;
}

static void emit_ascii_string(const char *s)
{
    const unsigned char *p = (const unsigned char *)(s ? s : "");
    putchar('"');
    while (*p) {
        unsigned int cp;
        size_t n = utf8_next(p, &cp);
        if (cp == '"')            fputs("\\\"", stdout);
        else if (cp == '\\')      fputs("\\\\", stdout);
        else if (cp == '\n')      fputs("\\n", stdout);
        else if (cp == '\r')      fputs("\\r", stdout);
        else if (cp == '\t')      fputs("\\t", stdout);
        else if (cp >= 0x20 && cp <= 0x7e) putchar((int)cp);
        else if (cp <= 0xFFFF)    printf("\\u%04x", cp);
        else {
            unsigned int v = cp - 0x10000u;
            printf("\\u%04x\\u%04x", 0xD800u | (v >> 10), 0xDC00u | (v & 0x3FFu));
        }
        p += n;
    }
    putchar('"');
}

static void run_case(const char *line, size_t idx)
{
    const char *content = NULL;
    json_t *row = NULL;

    row = json_parse(line, NULL);
    if (row && row->type == JSON_OBJECT) content = json_get_str(row, "in", NULL);

    printf("{\"i\":%zu,\"valid\":", idx);
    if (!content) {
        /* A case line without {"in": <string>} is a broken fixture, not an
         * answer. Say so instead of measuring the empty document. */
        printf("false,\"err\":\"HARNESS: case line is not {\\\"in\\\": <string>}\"}\n");
    } else {
        char *out = file_lint_json(content);
        int valid = 0;
        const char *err = "";
        json_t *res = out ? json_parse(out, NULL) : NULL;
        if (res) {
            const json_t *v = json_obj_get(res, "valid");
            const json_t *e = json_obj_get(res, "error");
            if (v && v->type == JSON_BOOL) valid = v->bool_val ? 1 : 0;
            if (e && e->type == JSON_STRING) err = e->str_val ? e->str_val : "";
        } else {
            err = out ? out : "";
        }
        printf("%s,\"err\":", valid ? "true" : "false");
        emit_ascii_string(err);
        fputs("}\n", stdout);
        if (res) json_free(res);
        free(out);
    }
    if (row) json_free(row);
}

int main(int argc, char **argv)
{
    FILE *in = stdin;
    if (argc > 1) {
        in = fopen(argv[1], "rb");
        if (!in) {
            fprintf(stderr, "usage: %s [cases.jsonl]\n", argv[0]);
            return 2;
        }
    }
    char *text = read_all(in);
    if (in != stdin) fclose(in);
    if (!text) return 2;

    size_t idx = 0;
    char *p = text;
    while (*p) {
        char *nl = strchr(p, '\n');
        if (nl) *nl = '\0';
        size_t len = strlen(p);
        if (len && p[len - 1] == '\r') p[len - 1] = '\0';
        if (*p) {                       /* skip blank lines, count only cases */
            run_case(p, idx);
            idx++;
        }
        if (!nl) break;
        p = nl + 1;
    }
    free(text);
    return 0;
}
