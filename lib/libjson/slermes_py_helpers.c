/* slermes_py_helpers.c — canonical implementations for the helpers that
 * the clone census (2026-12-10) found copy-pasted across port files:
 * json truthiness (~540 clones), string duplication (~250), and the
 * __raise__ envelope builders/readers (~390). Per-file wrapper names in
 * src/ now forward here; semantics were verified per variant group
 * before merging (NULL handling, "message" vs "msg" key, presence vs
 * string-typed __raise__ predicate). */

#include "slermes_py_helpers.h"

#include <stdlib.h>
#include <string.h>

int slermes_json_truthy(const json_t *v) {
    if (!v) return 0;
    switch (v->type) {
    case JSON_NULL:   return 0;
    case JSON_BOOL:   return v->bool_val ? 1 : 0;
    case JSON_NUMBER: return v->num_val != 0.0 ? 1 : 0;
    case JSON_STRING: return (v->str_val && v->str_val[0] != 0) ? 1 : 0;
    case JSON_ARRAY:  return json_len(v) > 0 ? 1 : 0;
    case JSON_OBJECT: return json_object_size(v) > 0 ? 1 : 0;
    default:          return 0;
    }
}

char *slermes_strdup_or_empty(const char *s) {
    size_t n;
    char *p;
    if (!s) s = "";
    n = strlen(s);
    p = (char *)malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n + 1);
    return p;
}

char *slermes_strdup(const char *s) {
    size_t n;
    char *p;
    if (!s) return NULL;
    n = strlen(s);
    p = (char *)malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n + 1);
    return p;
}

char *slermes_strndup_n(const char *s, size_t n) {
    char *p = (char *)malloc(n + 1);
    if (p) {
        memcpy(p, s, n);
        p[n] = 0;
    }
    return p;
}

json_t *slermes_raise_spec(const char *type, const char *message) {
    json_t *e = json_object();
    json_set_hdr(e, "__raise__", type);
    json_set_hdr(e, "message", message ? message : "");
    return e;
}

json_t *slermes_raise_spec_s(const char *type, const char *message) {
    json_t *o = json_object();
    json_set(o, "__raise__", json_string(type));
    json_set(o, "message", json_string(message ? message : ""));
    return o;
}

json_t *slermes_raise_spec_msg(const char *cls, const char *msg) {
    json_t *o = json_object();
    json_set(o, "__raise__", json_string(cls));
    json_set(o, "msg", json_string(msg ? msg : ""));
    return o;
}

const char *slermes_raise_kind(const json_t *r) {
    const json_t *k = r ? json_obj_get(r, "__raise__") : NULL;
    return (k && k->type == JSON_STRING) ? k->str_val : "";
}

const char *slermes_raise_kind_null(const json_t *r) {
    const json_t *k;
    if (!r || r->type != JSON_OBJECT) return NULL;
    k = json_obj_get(r, "__raise__");
    return (k && k->type == JSON_STRING) ? k->str_val : NULL;
}

bool slermes_raised_string(const json_t *r) {
    const json_t *k;
    if (!r || r->type != JSON_OBJECT) return false;
    k = json_obj_get(r, "__raise__");
    return k && k->type == JSON_STRING;
}

bool slermes_raised_present(const json_t *r) {
    return r && r->type == JSON_OBJECT && json_obj_get(r, "__raise__") != NULL;
}
