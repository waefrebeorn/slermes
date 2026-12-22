/* gate: real__agent_skill_utils_py__yaml_load
 *
 * Fixture: a YAML document passed as a base64 string (argv re-encoding corrupts bytes and the shell
 * eats newlines). Cup: canonical JSON -- keys sorted, no spaces -- or "null" when the reference
 * would raise. Types are the point: a quoted scalar must stay a string.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern json_t *skill_yaml_load_json(const char *content);

static void b64d(const char *in, char *out, size_t cap) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int val = 0, bits = 0;
    size_t o = 0;
    for (const char *p = in; *p && *p != '='; p++) {
        const char *q = strchr(T, *p);
        if (!q) continue;
        val = (val << 6) | (int)(q - T);
        bits += 6;
        if (bits >= 8) { bits -= 8; if (o + 1 < cap) out[o++] = (char)((val >> bits) & 0xFF); }
    }
    out[o] = '\0';
}

static void emit(json_t *v, char *out, size_t cap, size_t *o) {
    char tmp[64];
    if (!v) { return; }
    switch (v->type) {
    case JSON_NULL: snprintf(tmp, sizeof tmp, "null"); break;
    case JSON_BOOL: snprintf(tmp, sizeof tmp, "%s", v->bool_val ? "true" : "false"); break;
    case JSON_NUMBER: {
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(tmp, sizeof tmp, "%lld", (long long)d);
        else { char fb[40]; json_float_repr(d, fb, sizeof fb); snprintf(tmp, sizeof tmp, "%s", fb); }
        break;
    }
    case JSON_STRING: {
        /* JSON-escape the string, keep non-ASCII as UTF-8 (Python: ensure_ascii=False) */
        size_t k = 0;
        if (*o + 1 < cap) out[(*o)++] = '"';
        for (const unsigned char *p = (const unsigned char *)v->str_val; *p; p++) {
            if (*o + 8 >= cap) break;
            if (*p == '"' || *p == '\\') { out[(*o)++] = '\\'; out[(*o)++] = (char)*p; }
            else if (*p == '\n') { out[(*o)++] = '\\'; out[(*o)++] = 'n'; }
            else if (*p < 0x20) { (*o) += (size_t)snprintf(out + *o, cap - *o, "\\u%04x", *p); }
            else out[(*o)++] = (char)*p;
        }
        if (*o + 1 < cap) out[(*o)++] = '"';
        out[*o] = '\0';
        (void)k;
        return;
    }
    case JSON_ARRAY:
        if (*o + 1 < cap) out[(*o)++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) if (*o + 1 < cap) out[(*o)++] = ',';
            emit(v->c.items[i], out, cap, o);
        }
        if (*o + 1 < cap) out[(*o)++] = ']';
        out[*o] = '\0';
        return;
    case JSON_OBJECT: {
        if (*o + 1 < cap) out[(*o)++] = '{';
        /* keys sorted: copy indices, insertion sort by key */
        size_t n = v->c.count;
        size_t *ord = malloc(n * sizeof *ord);
        if (!ord) return;
        for (size_t i = 0; i < n; i++) ord[i] = i;
        for (size_t i = 1; i < n; i++) {
            size_t cur = ord[i], j = i;
            while (j > 0 && strcmp(v->c.keys[ord[j-1]], v->c.keys[cur]) > 0) { ord[j] = ord[j-1]; j--; }
            ord[j] = cur;
        }
        for (size_t i = 0; i < n; i++) {
            if (i) if (*o + 1 < cap) out[(*o)++] = ',';
            json_t *k = json_string(v->c.keys[ord[i]]);
            emit(k, out, cap, o);
            json_free(k);
            if (*o + 1 < cap) out[(*o)++] = ':';
            emit(v->c.items[ord[i]], out, cap, o);
        }
        free(ord);
        if (*o + 1 < cap) out[(*o)++] = '}';
        out[*o] = '\0';
        return;
    }
    default: snprintf(tmp, sizeof tmp, "null"); break;
    }
    (*o) += (size_t)snprintf(out + *o, cap - *o, "%s", tmp);
}

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness yaml_load <b64-yaml>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("yaml_load");
        char *doc = malloc(65536);
        b64d(argv[i], doc, 65536);
        json_t *v = skill_yaml_load_json(doc);
        free(doc);
        char *out = calloc(1, 1 << 16);
        size_t o = 0;
        if (!v) snprintf(out, 1 << 16, "null");
        else { emit(v, out, 1 << 16, &o); }
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", out);
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        if (v) json_free(v);
        free(out);
        WCUP_END("yaml_load");
    }
    return 0;
}
