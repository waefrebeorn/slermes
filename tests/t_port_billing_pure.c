/*
 * Oracle harness for agent/billing_view.py pure helpers.
 *
 * Cases arrive either as argv[1] (a JSON array -- the historical shape) or, with
 * no argument, on stdin as JSONL, one case object per line, which is what
 * tests/bake_all_oracles.py feeds. Each case emits exactly one record carrying
 * its own question:
 *
 *   {"op":"ts_parse_payment_method","in":{"value":<raw>},"out":<parsed|null>}
 *
 * The "in" echo is not decoration: the bake replaces the case with this record,
 * so without it the oracle could not recompute what C was asked.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "libjson/json.h"
#include "billing_pure.h"

static char *read_all(FILE *f) {
    size_t cap = 4096, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    size_t rd;
    while ((rd = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += rd;
        if (len + 1 >= cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (!tmp) { free(buf); return NULL; }
            buf = tmp;
        }
    }
    buf[len] = '\0';
    return buf;
}

/* JSON array (file shape) or JSONL (stdin shape) -> array of case objects. */
static json_t *parse_cases(const char *text) {
    json_t *arr = json_array();
    if (!arr) return NULL;
    const char *p = text;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p == '[') {
        char *err = NULL;
        json_t *root = json_parse(text, &err);
        if (err) free(err);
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

static void run_case(json_t *c) {
    json_t *opj = json_obj_get(c, "op");
    const char *name = opj && opj->type == JSON_STRING ? opj->str_val : "";

    if (strcmp(name, "ts_parse_payment_method") == 0) {
        json_t *vj = json_obj_get(c, "value");
        char *js = vj ? json_serialize(vj) : strdup("null");
        char *r = ts_parse_payment_method(js);
        printf("{\"op\":\"ts_parse_payment_method\",\"in\":{\"value\":%s},\"out\":%s}\n",
               js ? js : "null", r ? r : "null");
        free(r);
        free(js);
        return;
    }
    /* Unknown op still emits one line, so the case count can never shift. */
    printf("{\"op\":\"unknown\"}\n");
}

int main(int argc, char **argv) {
    char *text = NULL;
    if (argc >= 2) {
        FILE *f = fopen(argv[1], "rb");
        if (!f) return 1;
        text = read_all(f);
        fclose(f);
    } else {
        text = read_all(stdin);
    }
    if (!text) return 1;

    json_t *cases = parse_cases(text);
    free(text);
    if (!cases) return 1;

    for (size_t i = 0; i < cases->c.count; i++)
        run_case(cases->c.items[i]);

    json_free(cases);
    return 0;
}
