/*
 * t_port_account_usage.c — faithful verification harness for
 * src/tools/account_usage.c (agent/account_usage.py).
 *
 * Reads a JSON array fixture from argv[1]; each element is one case with an
 * "op" discriminator covering the three pure helper ports:
 *   title_case_slug  -> "foo_bar-baz" -> "Foo Bar Baz"
 *   fmt_usd          -> f"${d:,.2f}" with thousands separators
 *   is_finite_num    -> finite real-number test
 * The Python oracle (tests/sta_oracle_account_usage.py) recomputes the SAME
 * helpers from the LIVE agent/account_usage.py; the runner diffs them.
 */

#include "hermes_core_types.h"
#include "hermes_json.h"
#include "hermes_account_usage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_all(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return NULL; }
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t r = fread(buf, 1, (size_t)n, f);
    buf[r] = '\0';
    fclose(f);
    return buf;
}

static json_t *emit_title_case(const json_t *c)
{
    /* The value is echoed with the answer, and JSON null means Python None: the
     * C helper signals None with a NULL pointer, which must not be flattened to
     * "" or a None-returning case would look like an empty-string case. */
    json_t *vj = json_obj_get(c, "value");
    const char *out = account_usage_title_case_slug(
        (vj && vj->type == JSON_STRING) ? vj->str_val : NULL);
    json_t *in = json_new_object();
    json_set(in, "value", vj ? json_copy(vj) : json_null());
    json_t *o = json_new_object();
    json_set(o, "fn", json_string("title_case_slug"));
    json_set(o, "in", in);
    json_set(o, "out", out ? json_string(out) : json_null());
    return o;
}

static json_t *emit_fmt_usd(const json_t *c)
{
    double d = json_get_num(c, "value", 0.0);
    char buf[64];
    account_usage_fmt_usd(d, buf, sizeof(buf));
    json_t *in = json_new_object();
    json_set(in, "value", json_number(d));
    json_t *o = json_new_object();
    json_set(o, "fn", json_string("fmt_usd"));
    json_set(o, "in", in);
    json_set(o, "out", json_string(buf));
    return o;
}

static json_t *emit_is_finite(const json_t *c)
{
    double v = json_get_num(c, "value", 0.0);
    bool fin = account_usage_is_finite_num(v);
    json_t *in = json_new_object();
    json_set(in, "value", json_number(v));
    json_t *o = json_new_object();
    json_set(o, "fn", json_string("is_finite_num"));
    json_set(o, "in", in);
    json_set(o, "out", json_bool(fin));
    return o;
}

static char *read_stream(FILE *f)
{
    size_t cap = 4096, len = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return NULL;
    size_t rd;
    while ((rd = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += rd;
        if (len + 1 >= cap) {
            cap *= 2;
            char *tmp = (char *)realloc(buf, cap);
            if (!tmp) { free(buf); return NULL; }
            buf = tmp;
        }
    }
    buf[len] = '\0';
    return buf;
}

/* JSON array (argv[1] shape) or JSONL (stdin shape, what the bake feeds). */
static json_t *parse_cases(const char *text)
{
    json_t *arr = json_array();
    if (!arr) return NULL;
    const char *p = text;
    while (*p && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++;
    if (*p == '[') {
        char *err = NULL;
        json_t *root = json_parse(text, &err);
        if (err) { fprintf(stderr, "parse error: %s\n", err); free(err); }
        if (root && root->type == JSON_ARRAY) { json_free(arr); return root; }
        if (root) json_free(root);
        json_free(arr);
        return NULL;
    }
    const char *line = p;
    while (*line) {
        const char *nl = strchr(line, '\n');
        size_t len = nl ? (size_t)(nl - line) : strlen(line);
        if (len) {
            char *one = strndup(line, len);
            char *err = NULL;
            json_t *c = json_parse(one, &err);
            if (err) free(err);
            if (c && c->type == JSON_OBJECT) json_append(arr, c);   /* steals */
            else if (c) json_free(c);
            free(one);
        }
        if (!nl) break;
        line = nl + 1;
    }
    return arr;
}

int main(int argc, char **argv)
{
    char *input = argc >= 2 ? read_all(argv[1]) : read_stream(stdin);
    if (!input) { fprintf(stderr, "cannot read %s\n", argc >= 2 ? argv[1] : "stdin"); return 2; }

    json_t *root = parse_cases(input);
    if (!root) { fprintf(stderr, "fixture must be a JSON array or JSONL\n"); free(input); return 2; }

    int n = json_array_size(root);
    for (int i = 0; i < n; i++) {
        json_t *c = json_get(root, i);
        const char *op = json_get_str(c, "op", "");
        json_t *o = NULL;
        if (strcmp(op, "title_case_slug") == 0)      o = emit_title_case(c);
        else if (strcmp(op, "fmt_usd") == 0)         o = emit_fmt_usd(c);
        else if (strcmp(op, "is_finite_num") == 0)   o = emit_is_finite(c);
        else { o = json_new_object(); json_set(o, "fn", json_string(op)); }

        char *ser = json_serialize(o);
        printf("%s\n", ser);
        free(ser);
        json_free(o);
    }
    free(input);
    return 0;
}
