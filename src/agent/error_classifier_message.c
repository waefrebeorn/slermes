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

/* _is_openrouter_upstream_error(body, provider): OpenRouter's "Provider returned error" wrapper.
 * The strstr version in error_classifier.c compares the raw message without .strip() and decides the
 * metadata branch by looking for substrings anywhere in the body; a provider literally named
 * "openrouter" is the only case it gets right. */
int ec_is_openrouter_upstream_error(const char *body_json, const char *provider) {
    char *perr = NULL;
    json_t *body = body_json ? json_parse(body_json, &perr) : NULL;
    free(perr);
    if (!body || body->type != JSON_OBJECT) { if (body) json_free(body); return 0; }

    json_t *err = json_obj_get(body, "error");
    if (!err || err->type != JSON_OBJECT) { json_free(body); return 0; }

    json_t *msg = json_obj_get(err, "message");
    const char *mtext = (msg && msg->type == JSON_STRING) ? msg->str_val : "";
    char *mt = trim_dup(mtext);
    int match = 0;
    if (mt) {
        for (char *p = mt; *p; p++) *p = (char)tolower((unsigned char)*p);
        match = !strcmp(mt, "provider returned error");
        free(mt);
    }
    if (!match) { json_free(body); return 0; }

    char *pt = trim_dup(provider ? provider : "");
    int by_name = 0;
    if (pt) {
        for (char *p = pt; *p; p++) *p = (char)tolower((unsigned char)*p);
        by_name = !strcmp(pt, "openrouter");
        free(pt);
    }
    if (by_name) { json_free(body); return 1; }

    json_t *meta = json_obj_get(err, "metadata");
    int shaped = (meta && meta->type == JSON_OBJECT) &&
                 (json_obj_get(meta, "raw") != NULL || json_obj_get(meta, "provider_name") != NULL);
    json_free(body);
    return shaped ? 1 : 0;
}

/* _extract_upstream_provider_name(body): metadata.provider_name, stripped, or None.
 * The strstr version searched for `"provider_name"` in the remainder of the JSON after the word
 * "metadata", so a nested or later sibling key answered for it, and it returned the value unstripped. */
char *ec_extract_upstream_provider_name(const char *body_json) {
    char *perr = NULL;
    json_t *body = body_json ? json_parse(body_json, &perr) : NULL;
    free(perr);
    if (!body || body->type != JSON_OBJECT) { if (body) json_free(body); return NULL; }

    json_t *err = json_obj_get(body, "error");
    char *out = NULL;
    if (err && err->type == JSON_OBJECT) {
        json_t *meta = json_obj_get(err, "metadata");
        if (meta && meta->type == JSON_OBJECT) {
            json_t *name = json_obj_get(meta, "provider_name");
            if (name && name->type == JSON_STRING) {
                char *t = trim_dup(name->str_val);
                if (t && t[0]) out = t; else free(t);
            }
        }
    }
    json_free(body);
    return out;
}
