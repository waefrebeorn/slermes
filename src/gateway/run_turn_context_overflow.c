/* run_turn_context_overflow.c — port of gateway/run_turn_context_overflow.py.
 *
 * The point of the module is to keep compression OUT of turns that compression cannot fix: a content-policy block, a
 * rejected reasoning setting, a quota wall, an overloaded local server. Only a reason that names context pressure, or
 * text that names a size limit, may mark a failed turn as an overflow -- and an output-cap rejection must not, unless
 * the same text says the PROMPT is too long.
 */
#include "run_turn_context_overflow.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* agent/error_classifier.py:896-899 -- FailoverReason {context_overflow, payload_too_large, long_context_tier}. */
static const char *const CTV_PRESSURE[] = {"context_overflow", "payload_too_large", "long_context_tier"};
/* _GENERIC_REASONS = {format_error, unknown}: reasons that say nothing about WHAT was wrong. */
static const char *const CTV_GENERIC[] = {"format_error", "unknown"};

static const char *const CTV_PHRASES[] = {
    "context length", "context size", "context window",
    "maximum context", "token limit", "too many tokens",
    "reduce the length", "exceeds the limit",
    "request entity too large", "prompt is too long",
    "payload too large", "input is too long",
};
static const char *const CTV_EXPLICIT_INPUT[] = {"prompt is too long", "input is too long"};

static char *ctv_lower(const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    char *d = (char *)malloc(n + 1);
    if (!d) return NULL;
    for (size_t i = 0; i < n; i++) d[i] = (char)tolower((unsigned char)s[i]);
    d[n] = '\0';
    return d;
}

static int ctv_in_list(const char *v, const char *const *list, size_t n) {
    if (!v) return 0;
    for (size_t i = 0; i < n; i++) if (strcmp(v, list[i]) == 0) return 1;
    return 0;
}

int ctv_is_context_pressure_reason(const char *reason) {
    return ctv_in_list(reason, CTV_PRESSURE, sizeof(CTV_PRESSURE) / sizeof(*CTV_PRESSURE));
}

int ctv_overflow_verdict(const char *reason, const char *err_lower, long history_len) {
    const char *r = reason ? reason : "";
    const char *e = err_lower ? err_lower : "";
    if (ctv_is_context_pressure_reason(r)) return 1;
    if (r[0] && !ctv_in_list(r, CTV_GENERIC, sizeof(CTV_GENERIC) / sizeof(*CTV_GENERIC)))
        return 0;                       /* a wall compression cannot fix: never drop the user's turn for it */
    for (size_t i = 0; i < sizeof(CTV_PHRASES) / sizeof(*CTV_PHRASES); i++)
        if (strstr(e, CTV_PHRASES[i])) return 1;
    /* Legacy guess for a result no classifier stamped: a bare 400 counts only on a long session. */
    return !r[0] && strstr(e, "400") != NULL && history_len > 50;
}

/* Python truthiness of a JSON value: None/False/0/""/[]/{} are falsy. */
static int ctv_truthy(const json_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_val && v->str_val[0];
        case JSON_ARRAY: return json_len(v) > 0;
        case JSON_OBJECT: return json_object_size(v) > 0;
        default: return 1;
    }
}

/* str(value or "") -- strings as-is, numbers in Python's repr, bools as True/False; containers are not modelled. */
static char *ctv_str_or_empty(const json_t *v) {
    char buf[64];
    if (ctv_truthy(v) == 0) return calloc(1, 1);
    if (v->type == JSON_STRING) {
        size_t n = strlen(v->str_val);
        char *d = (char *)malloc(n + 1);
        if (d) memcpy(d, v->str_val, n + 1);
        return d;
    }
    if (v->type == JSON_BOOL) {
        const char *s = v->bool_val ? "True" : "False";
        char *d = (char *)malloc(strlen(s) + 1);
        if (d) memcpy(d, s, strlen(s) + 1);
        return d;
    }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
        else snprintf(buf, sizeof(buf), "%g", d);
        size_t n = strlen(buf);
        char *o = (char *)malloc(n + 1);
        if (o) memcpy(o, buf, n + 1);
        return o;
    }
    return calloc(1, 1);
}

static char *ctv_strip(char *s) {
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    size_t i = 0;
    while (s[i] && isspace((unsigned char)s[i])) i++;
    if (i) memmove(s, s + i, n - i + 1);
    return s;
}

int ctv_is_context_overflow_failure_result(const json_t *agent_result, long history_len) {
    if (!agent_result || agent_result->type != JSON_OBJECT) return 0;
    if (!ctv_truthy(json_obj_get(agent_result, "failed"))) return 0;
    if (ctv_truthy(json_obj_get(agent_result, "compression_exhausted"))) return 1;
    char *reason_raw = ctv_str_or_empty(json_obj_get(agent_result, "failure_reason"));
    char *reason = reason_raw ? ctv_strip(reason_raw) : NULL;
    char *err_raw = ctv_str_or_empty(json_obj_get(agent_result, "error"));
    char *err = ctv_lower(err_raw);
    int v = ctv_overflow_verdict(reason, err, history_len);
    free(reason_raw);
    free(err_raw);
    free(err);
    return v;
}

int ctv_is_context_overflow_exception(const char *error_text, const json_t *history,
                                      const json_t *last_prompt_tokens, const ctv_io_t *io) {
    const char *text = error_text ? error_text : "";
    char *lower = ctv_lower(text);
    if (!lower) return 0;
    long num_messages = (history && history->type == JSON_ARRAY) ? (long)json_len(history) : 0;
    char *reason = NULL;
    int verdict = 0;

    int output_cap = 0;
    if (io && io->is_output_cap_error && io->is_output_cap_error(text, io->ud)) output_cap = 1;
    if (!output_cap && io && io->parse_available_output_tokens) {
        double budget = 0.0;
        if (io->parse_available_output_tokens(text, &budget, io->ud)) output_cap = 1;
    }
    if (output_cap) {
        int explicit_input = 0;
        for (size_t i = 0; i < sizeof(CTV_EXPLICIT_INPUT) / sizeof(*CTV_EXPLICIT_INPUT); i++)
            if (strstr(lower, CTV_EXPLICIT_INPUT[i])) explicit_input = 1;
        if (!explicit_input) { free(lower); return 0; }
    }
    /* A malformed stored count must not cost the classification; estimate instead. */
    int valid = last_prompt_tokens && last_prompt_tokens->type == JSON_NUMBER;
    double known = (valid && last_prompt_tokens->num_val > 0) ? last_prompt_tokens->num_val : 0.0;
    double approx = known;
    if (approx <= 0.0 && io && io->estimate_messages_tokens_rough)
        approx = io->estimate_messages_tokens_rough(history, io->ud);

    const char *classified = NULL;
    if (io && io->classify_reason) classified = io->classify_reason(text, approx, num_messages, io->ud);
    reason = classified ? strdup(classified) : strdup("");     /* except -> reason = "" */
    verdict = ctv_overflow_verdict(reason, lower, num_messages);
    free(reason);
    free(lower);
    return verdict;
}
