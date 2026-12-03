/*
 * port_agent_error_classifier.c — C port of agent/error_classifier.c
 */

#include "hermes_logger.h"
#include "libjson/json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* PoP: cli_agent_error_classifier_is_auth @ agent/error_classifier.py:is_auth */

/* Port of Python agent/error_classifier.py:is_auth */
/* Check if the error reason is an authentication error.
 * Note: The PoP annotation maps to error_is_auth in the header. */
int cli_agent_error_classifier_is_auth(const char *reason)
{
    if (!reason) return 0;
    /* Check for auth-related failover reasons */
    if (strcmp(reason, "auth") == 0 || strcmp(reason, "auth_permanent") == 0) {
        return 1;
    }
    return 0;
}

/* PoP: cli_agent_error_classifier__extract_status_code @ agent/error_classifier.py:_extract_status_code */

/* Port of Python agent/error_classifier.py:_extract_status_code */
/* Walk the error and its cause chain to find an HTTP status code. */
/* In C, we extract from a JSON error representation. */
int cli_agent_error_classifier__extract_status_code(const char *error_json)
{
    if (!error_json) return 0;

    /* Look for "status_code" or "status" in the JSON error */
    const char *key;

    key = strstr(error_json, "\"status_code\"");
    if (key) {
        key += 13; /* skip '"status_code"' */
        while (*key == ' ' || *key == '\t' || *key == ':') key++;
        int code = atoi(key);
        if (code >= 100 && code < 600) return code;
    }

    key = strstr(error_json, "\"status\"");
    if (key) {
        key += 8; /* skip '"status"' */
        while (*key == ' ' || *key == '\t' || *key == ':') key++;
        int code = atoi(key);
        if (code >= 100 && code < 600) return code;
    }

    return 0; /* not found */
}

/* PoP: cli_agent_error_classifier__extract_error_body @ agent/error_classifier.py:_extract_error_body */

/* Port of Python agent/error_classifier.py:_extract_error_body */
/* Extract the structured error body from an SDK exception. */
char *cli_agent_error_classifier__extract_error_body(const char *error_json)
{
    if (!error_json) {
        return strdup("{}");
    }

    /* Try to extract the "body" field from JSON */
    const char *body = strstr(error_json, "\"body\"");
    if (body) {
        body += 6; /* skip '"body"' */
        while (*body == ' ' || *body == '\t' || *body == ':') body++;
        if (*body == '{') {
            /* Find matching closing brace */
            int depth = 0;
            const char *end = body;
            for (; *end; end++) {
                if (*end == '{') depth++;
                else if (*end == '}') {
                    depth--;
                    if (depth == 0) { end++; break; }
                }
            }
            size_t len = (size_t)(end - body);
            char *result = (char *)malloc(len + 1);
            if (result) {
                memcpy(result, body, len);
                result[len] = '\0';
                return result;
            }
        }
    }

    /* Try response.json() equivalent: look for "error" field */
    const char *err = strstr(error_json, "\"error\"");
    if (err) {
        err += 7; /* skip '"error"' */
        while (*err == ' ' || *err == '\t' || *err == ':') err++;
        if (*err == '{') {
            int depth = 0;
            const char *end = err;
            for (; *end; end++) {
                if (*end == '{') depth++;
                else if (*end == '}') {
                    depth--;
                    if (depth == 0) { end++; break; }
                }
            }
            size_t len = (size_t)(end - err);
            char *result = (char *)malloc(len + 3);
            if (result) {
                result[0] = '{';
                memcpy(result + 1, err, len);
                result[len + 1] = '}';
                result[len + 2] = '\0';
                return result;
            }
        }
    }

    return strdup("{}");
}

/* PoP: cli_agent_error_classifier__extract_message @ agent/error_classifier.py:_extract_message */

/* The strstr scanner that used to live here saw only `error.message` and a top-level `message`: it
 * never looked at errorMessage, errorArgs.reason or detail (string or object), never stripped the
 * candidate, never skipped a blank one, and never fell back to str(error). The real candidate walk is
 * in error_classifier_message.c; this keeps the old symbol for anything that links it and treats its
 * argument as the body. */
char *ec_extract_message(const char *error_str, const char *body_json);

char *cli_agent_error_classifier__extract_message(const char *error_json)
{
    return ec_extract_message("", error_json ? error_json : "{}");
}

/* PoP: cli_agent_error_classifier__is_openrouter_upstream_error @ agent/error_classifier.py:_is_openrouter_upstream_error */

/* Port of Python agent/error_classifier.py:_is_openrouter_upstream_error */
/* Detect OpenRouter's aggregator-wrapped upstream provider errors.
 * body is a JSON object string; provider is the configured provider slug. */
int ec_is_openrouter_upstream_error(const char *body_json, const char *provider);

int cli_agent_error_classifier__is_openrouter_upstream_error(const char *body_json,
                                                             const char *provider)
{
    return ec_is_openrouter_upstream_error(body_json, provider);
}

/* PoP: string @ agent/error_classifier.py:_extract_upstream_provider_name */

/* Port of Python agent/error_classifier.py:_extract_upstream_provider_name */
/* Pull the upstream provider name out of OpenRouter's error metadata.
 * Returns a malloc'd string (caller frees) or NULL. */
char *ec_extract_upstream_provider_name(const char *body_json);

char *cli_agent_error_classifier__extract_upstream_provider_name(const char *body_json)
{
    return ec_extract_upstream_provider_name(body_json);
}

/* PoP: cli_agent_error_classifier_model_id_missing_known_prefix @ agent/error_classifier.py:_model_id_missing_known_prefix */
/* True when a bare model id is only known to the provider as `vendor/id`.
 * Some providers answer a malformed model id with a naked 404 that names
 * nothing (NVIDIA NIM returns "404 page not found" for a bare id). Consulting
 * the curated catalogue tells the two apart: if the id carries no "/" but the
 * catalogue has exactly one entry ending in "/<id>", the prefix was dropped
 * and the failure is deterministic. Never guesses — an id absent from the
 * catalogue returns False so genuine endpoint problems keep their retryable
 * "unknown" classification. */
int cli_agent_error_classifier_model_id_missing_known_prefix(const char *model, const char *provider)
{
    /* name = (model or "").strip() */
    const char *name = model ? model : "";
    while (*name == ' ' || *name == '\t') name++;
    size_t l = strlen(name);
    while (l > 0 && (name[l-1] == ' ' || name[l-1] == '\t')) l--;
    if (l == 0 || memchr(name, '/', l)) return 0;
    /* suggest_prefixed_model_id((provider or "").strip(), name) → bool */
    const char *prov = provider ? provider : "";
    while (*prov == ' ' || *prov == '\t') prov++;
    extern char *model_suggest_prefixed_model_id(const char *provider, const char *model_name);
    char *sug = model_suggest_prefixed_model_id(prov, name);
    int result = sug != NULL;
    free(sug);
    return result;
}


/* ── billing ambiguity + usage-limit transient signals (gap closure) ───── */

/* PoP: _UNVERIFIED_BILLING_PATTERNS @ agent/error_classifier.py */
static const char *const UNVERIFIED_BILLING_PATTERNS[] = {
    "out of extra usage", NULL,
};

/* PoP: _billing_ambiguity_context @ agent/error_classifier.py
 * error_context marking a billing verdict as unverified. Returns true and
 * fills the two flags when a pattern matches (LIVE returns {} otherwise). */
bool ecl_billing_ambiguity_context(const char *error_msg,
                                   bool *unverified, bool *possible_content_filter)
{
    if (!error_msg) return false;
    for (int k = 0; UNVERIFIED_BILLING_PATTERNS[k]; k++)
        if (strstr(error_msg, UNVERIFIED_BILLING_PATTERNS[k])) {
            if (unverified) *unverified = true;
            if (possible_content_filter) *possible_content_filter = true;
            return true;
        }
    return false;
}

static const char *const USAGE_LIMIT_TRANSIENT_SIGNALS[] = {
    "try again", "retry", "resets at", "reset in", "resets in",
    "reset after", "available in", "wait", "requests remaining",
    "periodic", "window", "per minute", "per second", NULL,
};

/* PoP: _has_usage_limit_transient_signal @ agent/error_classifier.py
 * True when the usage-limit response identifies a reset window: message
 * patterns, payload/body error-node reset fields, or Retry-After headers
 * (case-insensitive per LIVE's dual-case header probes). */
bool ecl_has_usage_limit_transient_signal(const char *error_msg,
                                          const json_t *body,
                                          const char *const *header_names,
                                          const char *const *header_values,
                                          size_t n_headers)
{
    if (error_msg) {
        for (int k = 0; USAGE_LIMIT_TRANSIENT_SIGNALS[k]; k++)
            if (strstr(error_msg, USAGE_LIMIT_TRANSIENT_SIGNALS[k]))
                return true;
    }

    static const char *const RESET_FIELDS[] = {
        "resets_in_seconds", "resets_at", "reset_at", "retry_after", NULL,
    };
    /* payloads = [body] + body["error"] when that node is an object */
    const json_t *payloads[2] = { body, NULL };
    int n_payloads = body ? 1 : 0;
    if (body && body->type == JSON_OBJECT) {
        json_t *err_node = json_obj_get(body, "error");
        if (err_node && err_node->type == JSON_OBJECT)
            payloads[n_payloads++] = err_node;
    }
    for (int pi = 0; pi < n_payloads; pi++) {
        const json_t *payload = payloads[pi];
        if (!payload || payload->type != JSON_OBJECT) continue;
        for (int f = 0; RESET_FIELDS[f]; f++) {
            json_t *v = json_obj_get(payload, RESET_FIELDS[f]);
            if (v && v->type != JSON_NULL &&
                !(v->type == JSON_STRING && !v->str_val))
                return true;
        }
    }

    for (size_t h = 0; h < n_headers; h++) {
        if (!header_names || !header_names[h]) continue;
        if (strcasecmp(header_names[h], "retry-after") == 0 ||
            strcasecmp(header_names[h], "x-ratelimit-reset") == 0) {
            if (header_values && header_values[h] && header_values[h][0])
                return true;
        }
    }
    return false;
}
