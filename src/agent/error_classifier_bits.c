/* Port of the three error_classifier helpers that read an exception double:
 *
 *   agent/error_classifier.py:is_auth            (FailoverReason property)
 *   agent/error_classifier.py:_extract_status_code
 *   agent/error_classifier.py:_extract_error_body
 *
 * The C versions in src/agent/error_classifier.c strstr the JSON text for
 * "status_code"/"status"/"body" anywhere in the document, so they miss the
 * places Python actually looks: an int on ``attrs``, the botocore
 * ``response.ResponseMetadata.HTTPStatusCode``, a status-less APIError whose
 * ``body.error.code`` carries the HTTP status, and the __cause__/__context__
 * chain (max 5 deep) that every one of these walks first.
 *
 * They live in their own translation unit because a gate that links
 * error_classifier.c drags the whole classifier -- and every symbol its
 * siblings reference -- into the link line.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json.h"

#define EC_CAUSE_MAX 5

static const json_t *attrs_of(const json_t *exc) {
    if (!exc || exc->type != JSON_OBJECT) return NULL;
    const json_t *a = json_obj_get(exc, "attrs");
    if (a && a->type == JSON_OBJECT) return a;
    return exc;                       /* a bare attribute mapping is also accepted */
}

static int as_int(const json_t *n, int *out) {
    if (n && n->type == JSON_NUMBER) { *out = (int)n->num_val; return 1; }
    return 0;
}

/* _status_of(exc) */
static int status_of(const json_t *exc) {
    const json_t *attrs = attrs_of(exc);
    int code;
    if (attrs && as_int(json_obj_get(attrs, "status_code"), &code)) return code;
    if (attrs && as_int(json_obj_get(attrs, "status"), &code) && code >= 100 && code < 600) return code;

    const json_t *resp = attrs ? json_obj_get(attrs, "response") : NULL;
    if (resp && resp->type == JSON_OBJECT) {
        const json_t *meta = json_obj_get(resp, "ResponseMetadata");
        if (meta) {
            /* botocore dict response: only ResponseMetadata.HTTPStatusCode
             * counts (Python getattr on a dict finds no status_code attr). */
            if (meta->type == JSON_OBJECT &&
                as_int(json_obj_get(meta, "HTTPStatusCode"), &code) &&
                code >= 100 && code < 600) return code;
            return -1;
        }
        if (as_int(json_obj_get(resp, "status_code"), &code) && code >= 100 && code < 600) return code;
    }
    return -1;
}

/* _body_of(exc): attrs.body when it is a dict, else response.json() when that is a dict */
static const json_t *body_of(const json_t *exc) {
    const json_t *attrs = attrs_of(exc);
    if (!attrs) return NULL;
    const json_t *body = json_obj_get(attrs, "body");
    if (body && body->type == JSON_OBJECT) return body;
    const json_t *resp = json_obj_get(attrs, "response");
    if (resp && resp->type == JSON_OBJECT) {
        const json_t *json_body = json_obj_get(resp, "__json__");
        if (json_body && json_body->type == JSON_OBJECT) return json_body;
        if (json_obj_get(resp, "error")) return resp;
    }
    return NULL;
}

static const json_t *cause_of(const json_t *exc) {
    const json_t *c = json_obj_get(exc, "cause");
    if (c && c->type == JSON_OBJECT) return c;
    c = json_obj_get(exc, "context");
    if (c && c->type == JSON_OBJECT) return c;
    return NULL;
}

/* _status_code_from_body(body): a numeric 400..599 in error.code/status/status_code/http_status */
static int status_code_from_body(const json_t *body) {
    if (!body || body->type != JSON_OBJECT) return -1;
    const json_t *err = json_obj_get(body, "error");
    const json_t *obj = (err && err->type == JSON_OBJECT) ? err : body;
    static const char *const KEYS[] = { "status_code", "status", "http_status", "code", NULL };
    int code;
    for (int i = 0; KEYS[i]; i++)
        if (as_int(json_obj_get(obj, KEYS[i]), &code) && code >= 400 && code < 600) return code;
    if (obj != body && as_int(json_obj_get(body, "code"), &code) && code >= 400 && code < 600) return code;
    return -1;
}

/* FailoverReason.is_auth */
int ec_is_auth(const char *reason) {
    if (!reason) return 0;
    return strcmp(reason, "auth") == 0 || strcmp(reason, "auth_permanent") == 0;
}

/* _extract_status_code(error): status on the chain, else a body-carried 400..599 */
int ec_extract_status_code(const char *exc_json) {
    if (!exc_json || !*exc_json) return 0;
    char *err = NULL;
    json_t *root = json_parse(exc_json, &err);
    free(err);
    if (!root) return 0;

    int result = -1;
    const json_t *cur = root;
    for (int i = 0; i < EC_CAUSE_MAX && cur; i++) {
        int s = status_of(cur);
        if (s != -1) { result = s; break; }
        cur = cause_of(cur);
    }
    if (result == -1) {
        cur = root;
        for (int i = 0; i < EC_CAUSE_MAX && cur; i++) {
            const json_t *b = body_of(cur);
            int s = status_code_from_body(b);
            if (s != -1) { result = s; break; }
            cur = cause_of(cur);
        }
    }
    json_free(root);
    return result == -1 ? 0 : result;
}

/* _extract_error_body(error): structured body from the exception or its cause chain */
char *ec_extract_error_body(const char *exc_json) {
    const char *empty = "{}";
    if (!exc_json || !*exc_json) return strdup(empty);
    char *err = NULL;
    json_t *root = json_parse(exc_json, &err);
    free(err);
    if (!root) return strdup(empty);

    char *out = NULL;
    const json_t *cur = root;
    for (int i = 0; i < EC_CAUSE_MAX && cur; i++) {
        const json_t *b = body_of(cur);
        if (b) { out = json_dumps_default((json_t *)b); break; }
        cur = cause_of(cur);
    }
    json_free(root);
    return out ? out : strdup(empty);
}
