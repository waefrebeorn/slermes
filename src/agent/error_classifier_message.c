/* error_classifier_message.c -- _extract_message from agent/error_classifier.py.
 *
 * The C version in error_classifier.c is a strstr scanner over the raw JSON text: it looks for the
 * literal `"error"` then `"message"`, and for a plain `"message"`. Everything else
 * _body_message_candidates() yields is invisible to it:
 *
 *     body["error"]["message"]   (OpenAI)
 *     body["message"]            (flat)
 *     body["errorMessage"]       (litellm / Bedrock proxy)
 *     body["errorArgs"]["reason"]
 *     body["detail"]             (FastAPI/Starlette and the Codex gateway) -- a string, or an object
 *                                whose "message" is taken
 *
 * and it never strips the candidate, never skips a blank one to look at the next, and never falls
 * back to str(error). A descriptive rejection therefore read as a bare 400 and the large-session
 * heuristic sent it into compression.
 *
 * This version parses the body once and walks the candidate list in the same order.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "json.h"

#define EC_MSG_MAX 500

static char *trim_dup(const char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    const char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) e--;
    size_t n = (size_t)(e - s);
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n);
    out[n] = 0;
    return out;
}

static const char *obj_str(const json_t *obj, const char *key) {
    if (!obj || obj->type != JSON_OBJECT) return NULL;
    const json_t *v = json_obj_get(obj, key);
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

/* _body_message_candidates(body), in order; returns the first str candidate that survives strip. */
static char *first_candidate(const json_t *body) {
    const json_t *err = (body && body->type == JSON_OBJECT) ? json_obj_get(body, "error") : NULL;
    if (err && err->type != JSON_OBJECT) err = NULL;

    const char *cands[8];
    int n = 0;
    cands[n++] = obj_str(err, "message");                        /* error.message */
    cands[n++] = obj_str(body, "message");                       /* body.message */
    cands[n++] = obj_str(body, "errorMessage");                  /* errorMessage */
    const json_t *args = (body && body->type == JSON_OBJECT) ? json_obj_get(body, "errorArgs") : NULL;
    cands[n++] = (args && args->type == JSON_OBJECT) ? obj_str(args, "reason") : NULL;
    const json_t *detail = (body && body->type == JSON_OBJECT) ? json_obj_get(body, "detail") : NULL;
    if (detail && detail->type == JSON_OBJECT) cands[n++] = obj_str(detail, "message");
    else if (detail && detail->type == JSON_STRING) cands[n++] = detail->str_val;
    else cands[n++] = NULL;

    for (int i = 0; i < n; i++) {
        if (!cands[i]) continue;
        char *t = trim_dup(cands[i]);
        if (t && t[0]) return t;          /* isinstance(m, str) and m.strip() */
        free(t);
    }
    return NULL;
}

/* _extract_message(error, body) -> (msg.strip() if msg else str(error))[:500] */
char *ec_extract_message(const char *error_str, const char *body_json) {
    char *perr = NULL;
    json_t *body = body_json ? json_parse(body_json, &perr) : NULL;
    free(perr);

    char *msg = first_candidate(body);
    if (body) json_free(body);
    if (!msg) msg = trim_dup(error_str ? error_str : "");

    if (!msg) return strdup("");
    size_t n = strlen(msg);
    if (n > EC_MSG_MAX) { msg[EC_MSG_MAX] = 0; }
    return msg;
}
