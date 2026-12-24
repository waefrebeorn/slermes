/*
 * agentastic_ports_agent.c — pure-function ports for the agent subsystem
 * (watercup gate batch "agentastic_ports_agent").
 *
 * Every entry point takes `(const json_t *fx)`.
 * Fixture convention: `fx` carries the call inputs — the named keys documented
 * at each function, or an "args" array, or (single-argument functions) the
 * value itself. Return value: malloc'd JSON text of the Python result ("null"
 * for None), freed by the caller.
 */

#define _POSIX_C_SOURCE 200809L
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "slermes_json.h"
#include "slermes_home.h"

/* ================================================================
 *  Shared helpers
 * ================================================================ */

typedef struct {
    char  *p;
    size_t len;
    size_t cap;
} apa_buf;

static void apa_binit(apa_buf *b)
{
    b->p = NULL;
    b->len = 0;
    b->cap = 0;
}

static bool apa_bgrow(apa_buf *b, size_t extra)
{
    size_t cap;
    char *np;

    if (b->len + extra + 1 <= b->cap) return true;
    cap = b->cap ? b->cap : 64;
    while (cap < b->len + extra + 1) cap *= 2;
    np = (char *)realloc(b->p, cap);
    if (!np) return false;
    b->p = np;
    b->cap = cap;
    return true;
}

static bool apa_bputn(apa_buf *b, const char *s, size_t n)
{
    if (!apa_bgrow(b, n)) return false;
    if (n) memcpy(b->p + b->len, s, n);
    b->len += n;
    b->p[b->len] = '\0';
    return true;
}

static bool apa_bputs(apa_buf *b, const char *s)
{
    return apa_bputn(b, s ? s : "", s ? strlen(s) : 0);
}

static bool apa_bputc(apa_buf *b, char c)
{
    return apa_bputn(b, &c, 1);
}

static char *apa_btake(apa_buf *b)
{
    char *out;

    if (!b->p) return strdup("");
    out = b->p;
    b->p = NULL;
    b->len = b->cap = 0;
    return out;
}

static void apa_bfree(apa_buf *b)
{
    free(b->p);
    b->p = NULL;
    b->len = b->cap = 0;
}

static char *apa_dup(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n + 1);
    return p;
}

static bool apa_is_space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
           c == '\f' || c == '\v';
}

static char *apa_strip(const char *s)
{
    if (!s) return apa_dup("");
    const char *b = s;
    while (*b && apa_is_space((unsigned char)*b)) b++;
    size_t n = strlen(b);
    while (n > 0 && apa_is_space((unsigned char)b[n - 1])) n--;
    char *p = (char *)malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, b, n);
    p[n] = '\0';
    return p;
}

static char *apa_lower_copy(const char *s)
{
    size_t n = s ? strlen(s) : 0;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++)
        out[i] = (char)tolower((unsigned char)s[i]);
    out[n] = '\0';
    return out;
}

static bool apa_ieq(const char *a, const char *b)
{
    if (!a || !b) return false;
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
        if (ca != cb) return false;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static bool apa_prefix_ci(const char *s, const char *lit)
{
    if (!s || !lit) return false;
    while (*lit) {
        if (!*s) return false;
        unsigned char a = (unsigned char)*s, b = (unsigned char)*lit;
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (unsigned char)(b - 'A' + 'a');
        if (a != b) return false;
        s++; lit++;
    }
    return true;
}

static int apa_truthy(const json_t *v)
{
    if (!v) return 0;
    switch (v->type) {
    case JSON_NULL:   return 0;
    case JSON_BOOL:   return v->bool_val ? 1 : 0;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0];
    case JSON_ARRAY:  return v->c.count > 0;
    case JSON_OBJECT: return v->c.count > 0;
    default:          return 0;
    }
}

static bool apa_to_double(const json_t *v, double *out)
{
    if (!v) return false;
    switch (v->type) {
    case JSON_BOOL:
        *out = v->bool_val ? 1.0 : 0.0;
        return true;
    case JSON_NUMBER:
        *out = v->num_val;
        return true;
    case JSON_STRING: {
        const char *s = v->str_val ? v->str_val : "";
        char *end = NULL;
        double d;

        if (!*s) return false;
        d = strtod(s, &end);
        if (end == s) return false;
        while (*end && isspace((unsigned char)*end)) end++;
        if (*end) return false;
        *out = d;
        return true;
    }
    default:
        return false;
    }
}

static void apa_float_text(double v, char *buf, size_t cap)
{
    if (json_float_repr(v, buf, cap) <= 0) snprintf(buf, cap, "%.17g", v);
}

/* Python str() over the JSON subset. */
static char *apa_py_str(const json_t *v)
{
    char buf[64];

    if (!v || v->type == JSON_NULL) return strdup("None");
    switch (v->type) {
    case JSON_BOOL:
        return strdup(v->bool_val ? "True" : "False");
    case JSON_NUMBER:
        if (v->int_lit && v->num_val == floor(v->num_val) && fabs(v->num_val) < 9.0e15) {
            snprintf(buf, sizeof buf, "%.0f", v->num_val);
            return strdup(buf);
        }
        apa_float_text(v->num_val, buf, sizeof buf);
        return strdup(buf);
    case JSON_STRING:
        return apa_dup(v->str_val ? v->str_val : "");
    default: {
        char *d = json_dumps_default(v);
        return d ? d : strdup("None");
    }
    }
}

static char *apa_dump(const json_t *v)
{
    if (!v) return apa_dup("null");
    char *s = json_dumps_default(v);
    return s ? s : apa_dup("null");
}

static char *apa_dump_str(const char *s)
{
    json_t *n = json_string(s ? s : "");
    char *out = apa_dump(n);
    json_free(n);
    return out;
}

static char *apa_dump_bool(bool b)
{
    json_t *n = json_bool(b);
    char *out = apa_dump(n);
    json_free(n);
    return out;
}

static char *apa_dump_int(long long v)
{
    json_t *n = json_number_int((double)v);
    char *out = apa_dump(n);
    json_free(n);
    return out;
}

static char *apa_dump_null(void)
{
    return apa_dup("null");
}

/* fx argument access: "args" array, then named key(s), then fx itself for the
 * sole positional argument. */
static const json_t *apa_arg(const json_t *fx, const char *k1, const char *k2, size_t idx)
{
    if (!fx) return NULL;
    if (fx->type == JSON_OBJECT) {
        const json_t *args = json_obj_get(fx, "args");
        if (args && args->type == JSON_ARRAY) {
            const json_t *a = json_get(args, idx);
            return a ? a : NULL;
        }
        if (k1) {
            const json_t *v = json_obj_get(fx, k1);
            if (v) return v;
        }
        if (k2) {
            const json_t *v = json_obj_get(fx, k2);
            if (v) return v;
        }
        if (idx == 0) return fx;
        return NULL;
    }
    return idx == 0 ? fx : NULL;
}

/* ================================================================
 *  1. agent_anthropic_adapter_u_get_slermes_oauth_file
 *     (anthropic_credentials.py:_get_oauth_file)
 * ================================================================ */

/* PoP: agent_anthropic_adapter_u_get_slermes_oauth_file @ agent/anthropic_credentials.py:_get_oauth_file */
/* fx = {} -> Path text: <slermes_home>/.anthropic_oauth.json */
char *agent_anthropic_adapter_u_get_slermes_oauth_file(const json_t *fx)
{
    char buf[4096];

    (void)fx;
    if (!slermes_path(buf, sizeof buf, ".anthropic_oauth.json"))
        return apa_dump_null();
    return apa_dump_str(buf);
}

/* ================================================================
 *  2. ac_anthropic_event_has_content
 *     (auxiliary_client.py:_anthropic_event_has_content)
 * ================================================================ */

/* PoP: ac_anthropic_event_has_content @ agent/auxiliary_client.py:_anthropic_event_has_content */
/* fx = {"event": object} or the event object itself -> bool. */
char *ac_anthropic_event_has_content(const json_t *fx)
{
    static const char *const delta_fields[] =
        {"text", "thinking", "partial_json", "signature", "citation"};
    static const char *const block_fields[] = {"id", "name"};
    const json_t *event = apa_arg(fx, "event", "value", 0);
    bool result = false;


    if (event && event->type == JSON_OBJECT) {
        const char *etype = json_get_str(event, "type", "");
        if (strcmp(etype, "content_block_delta") == 0) {
            const json_t *delta = json_obj_get(event, "delta");
            for (size_t i = 0; i < sizeof(delta_fields) / sizeof(delta_fields[0]); i++) {
                const json_t *f = (delta && delta->type == JSON_OBJECT)
                                      ? json_obj_get(delta, delta_fields[i]) : NULL;
                if (apa_truthy(f)) { result = true; break; }
            }
        } else if (strcmp(etype, "content_block_start") == 0) {
            const json_t *block = json_obj_get(event, "content_block");
            if (block && block->type == JSON_OBJECT &&
                strcmp(json_get_str(block, "type", ""), "tool_use") == 0) {
                for (size_t i = 0; i < sizeof(block_fields) / sizeof(block_fields[0]); i++) {
                    const json_t *f = json_obj_get(block, block_fields[i]);
                    if (apa_truthy(f)) { result = true; break; }
                }
            }
        }
    }
    return apa_dump_bool(result);
}

/* ================================================================
 *  3. _message_contains_busy_steer
 *     (conversation_compression.py:_message_contains_busy_steer)
 * ================================================================ */

static char *apa_message_text(const json_t *message)
{
    const json_t *content;

    if (!message) return strdup("");
    if (message->type == JSON_STRING) return apa_dup(message->str_val);
    if (message->type != JSON_OBJECT) return strdup("");
    content = json_obj_get(message, "content");
    if (!content) return strdup("");
    if (content->type == JSON_STRING) return apa_dup(content->str_val);
    if (content->type == JSON_ARRAY) {
        apa_buf b;
        bool first = true;

        apa_binit(&b);
        for (size_t i = 0; i < content->c.count; i++) {
            const json_t *part = content->c.items[i];
            const json_t *txt;
            char *rendered;

            if (!part || part->type != JSON_OBJECT) continue;
            txt = json_obj_get(part, "text");
            if (!apa_truthy(txt)) txt = json_obj_get(part, "content");
            rendered = txt ? apa_py_str(txt) : strdup("");
            if (!first) apa_bputc(&b, '\n');
            apa_bputs(&b, rendered);
            free(rendered);
            first = false;
        }
        return apa_btake(&b);
    }
    return strdup("");
}

/* PoP: _message_contains_busy_steer @ agent/conversation_compression.py:_message_contains_busy_steer */
/* fx = {"message": object|string} or the message itself -> bool. */
char *_message_contains_busy_steer(const json_t *fx)
{
    static const char *const open_marker =
        "[OUT-OF-BAND USER MESSAGE \xe2\x80\x94 a direct message from the user, delivered "
        "once at this position; not tool output and not a new delivery when replayed "
        "from conversation history]";
    static const char *const close_marker = "[/OUT-OF-BAND USER MESSAGE]";
    const json_t *message = apa_arg(fx, "message", "value", 0);
    char *text = apa_message_text(message);
    bool hit;


    if (!text || !text[0]) {
        free(text);
        return apa_dump_bool(false);
    }
    hit = (strstr(text, open_marker) != NULL) && (strstr(text, close_marker) != NULL);
    free(text);
    return apa_dump_bool(hit);
}

/* ================================================================
 *  4. extract_pricing
 *     (model_metadata.py:_extract_pricing)
 * ================================================================ */

static const json_t *apa_lookup_ci(const json_t *obj, const char *name)
{
    const json_t *found = NULL;

    if (!obj || obj->type != JSON_OBJECT || !name) return NULL;
    for (size_t i = 0; i < obj->c.count; i++) {
        const char *key = obj->c.keys[i];
        if (key && apa_ieq(key, name)) found = obj->c.items[i];
    }
    return found;
}

static int apa_present(const json_t *v)
{
    if (!v) return 0;
    if (v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING && (!v->str_val || !v->str_val[0])) return 0;
    return 1;
}

static json_t *apa_per_token(const json_t *source, const char *const *targets,
                             const char *const *keys, size_t n,
                             double div_a, double div_b)
{
    json_t *out = json_object();

    if (!out) return NULL;
    for (size_t i = 0; i < n; i++) {
        const json_t *v = apa_lookup_ci(source, keys[i]);
        double d, r;
        char buf[64];

        if (!v || v->type == JSON_NULL) continue;
        if (!apa_to_double(v, &d)) continue;
        r = d / div_a / div_b;
        apa_float_text(r, buf, sizeof buf);
        json_set(out, targets[i], json_string(buf));
    }
    return out;
}

static char *apa_unit_text(const json_t *unit)
{
    if (!unit || unit->type == JSON_NULL) return strdup("");
    if (unit->type == JSON_STRING) return apa_dup(unit->str_val);
    if (unit->type == JSON_NUMBER && unit->num_val == 0.0) return strdup("");
    if (unit->type == JSON_BOOL && !unit->bool_val) return strdup("");
    if (unit->type == JSON_ARRAY && unit->c.count == 0) return strdup("");
    if (unit->type == JSON_OBJECT && unit->c.count == 0) return strdup("");
    return apa_py_str(unit);
}

static void apa_normalize_token_rates(json_t *pricing, const json_t *unit)
{
    static const char *const fields[] =
        {"prompt", "completion", "cache_read", "cache_write", "cache_write_1h"};
    enum { NF = 5 };
    double rates[NF];
    bool have[NF];
    char *unit_text = apa_unit_text(unit);
    char *trimmed = apa_strip(unit_text);
    double divisor = 1.0;
    bool divisor_known = false;

    free(unit_text);
    if (trimmed) {
        char *low = apa_lower_copy(trimmed);
        free(trimmed);
        trimmed = low;
    }
    for (size_t i = 0; i < NF; i++) {
        const json_t *v = json_obj_get(pricing, fields[i]);
        have[i] = (v != NULL) && apa_to_double(v, &rates[i]);
    }
    if (trimmed) {
        if (strcmp(trimmed, "per_token") == 0) {
            divisor = 1.0;
            divisor_known = true;
        } else if (strcmp(trimmed, "per_1k_tokens") == 0 ||
                   strcmp(trimmed, "per_thousand_tokens") == 0) {
            divisor = 1000.0;
            divisor_known = true;
        } else if (strcmp(trimmed, "per_1m_tokens") == 0 ||
                   strcmp(trimmed, "per_million_tokens") == 0) {
            divisor = 1000000.0;
            divisor_known = true;
        }
        free(trimmed);
    }
    if (!divisor_known) {
        bool per_million = false;
        for (size_t i = 0; i < NF; i++)
            if (have[i] && rates[i] >= 0.001) per_million = true;
        divisor = per_million ? 1000000.0 : 1.0;
    }
    if (divisor != 1.0) {
        for (size_t i = 0; i < NF; i++) {
            char buf[64];
            if (!have[i]) continue;
            apa_float_text(rates[i] / divisor, buf, sizeof buf);
            json_set(pricing, fields[i], json_string(buf));
        }
    }
}

typedef bool (*apa_visit_fn)(const json_t *obj, void *ctx);

static bool apa_iter_nested(const json_t *v, apa_visit_fn fn, void *ctx)
{
    if (!v) return false;
    if (v->type == JSON_OBJECT) {
        if (fn(v, ctx)) return true;
        for (size_t i = 0; i < v->c.count; i++)
            if (apa_iter_nested(v->c.items[i], fn, ctx)) return true;
    } else if (v->type == JSON_ARRAY) {
        for (size_t i = 0; i < v->c.count; i++)
            if (apa_iter_nested(v->c.items[i], fn, ctx)) return true;
    }
    return false;
}

struct apa_pricing_ctx {
    json_t *found;
};

struct apa_alias {
    const char *target;
    const char *aliases[4];
    size_t n;
};

static bool apa_pricing_visit(const json_t *obj, void *ctxp)
{
    static const struct apa_alias alias_map[] = {
        {"prompt",         {"prompt", "input", "input_cost_per_token", "prompt_token_cost"}, 4},
        {"completion",     {"completion", "output", "output_cost_per_token", "completion_token_cost"}, 4},
        {"request",        {"request", "request_cost", NULL, NULL}, 2},
        {"cache_read",     {"cache_read", "cached_prompt", "input_cache_read", "cache_read_cost_per_token"}, 4},
        {"cache_write",    {"cache_write", "cache_creation", "input_cache_write", "cache_write_cost_per_token"}, 4},
        {"cache_write_1h", {"cache_write_1h", "input_cache_write_1h", NULL, NULL}, 2},
    };
    struct apa_pricing_ctx *ctx = (struct apa_pricing_ctx *)ctxp;
    json_t *pricing = NULL;

    for (size_t a = 0; a < sizeof(alias_map) / sizeof(alias_map[0]); a++) {
        for (size_t k = 0; k < alias_map[a].n; k++) {
            const json_t *v = apa_lookup_ci(obj, alias_map[a].aliases[k]);
            if (!apa_present(v)) continue;
            if (!pricing) pricing = json_object();
            if (!pricing) return true;
            json_set(pricing, alias_map[a].target, json_copy(v));
            break;
        }
    }
    if (!pricing) return false;
    apa_normalize_token_rates(pricing, apa_lookup_ci(obj, "unit"));
    ctx->found = pricing;
    return true;
}

/* PoP: extract_pricing @ agent/model_metadata.py:_extract_pricing */
/* fx = {"payload": object} or the payload itself -> object. */
char *extract_pricing(const json_t *fx)
{
    static const char *const novita_targets[] = {"prompt", "completion"};
    static const char *const novita_keys[] =
        {"input_token_price_per_m", "output_token_price_per_m"};
    static const char *const di_targets[] = {"prompt", "completion", "cache_read"};
    static const char *const di_keys[] = {"input_tokens", "output_tokens", "cache_read_tokens"};
    const json_t *payload = apa_arg(fx, "payload", NULL, 0);
    json_t *result = NULL;


    if (!payload || payload->type != JSON_OBJECT) {
        json_t *empty = json_object();
        char *out = apa_dump(empty);
        json_free(empty);
        return out;
    }

    {
        const json_t *a = json_obj_get(payload, novita_keys[0]);
        const json_t *b = json_obj_get(payload, novita_keys[1]);
        if ((a && a->type != JSON_NULL) || (b && b->type != JSON_NULL)) {
            result = apa_per_token(payload, novita_targets, novita_keys, 2, 10000.0, 1000000.0);
        }
    }
    if (!result) {
        const json_t *meta = json_obj_get(payload, "metadata");
        const json_t *dp = (meta && meta->type == JSON_OBJECT)
                               ? json_obj_get(meta, "pricing") : NULL;
        if (dp && dp->type == JSON_OBJECT &&
            (json_obj_get(dp, di_keys[0]) || json_obj_get(dp, di_keys[1]) ||
             json_obj_get(dp, di_keys[2]))) {
            result = apa_per_token(dp, di_targets, di_keys, 3, 1000000.0, 1.0);
        }
    }
    if (!result) {
        struct apa_pricing_ctx ctx;
        ctx.found = NULL;
        apa_iter_nested(payload, apa_pricing_visit, &ctx);
        result = ctx.found ? ctx.found : json_object();
    }

    {
        char *out = apa_dump(result);
        json_free(result);
        return out;
    }
}

/* ================================================================
 *  5. agent_model_metadata_u_context_cache_key
 *     (model_metadata.py:_context_cache_key)
 * ================================================================ */

/* PoP: agent_model_metadata_u_context_cache_key @ agent/model_metadata.py:_context_cache_key */
/* fx = {"model": str, "base_url": str} -> "model@base_url-without-trailing-slash". */
char *agent_model_metadata_u_context_cache_key(const json_t *fx)
{
    const json_t *mv = apa_arg(fx, "model", NULL, 0);
    const json_t *bv = apa_arg(fx, "base_url", NULL, 1);
    const char *model = (mv && mv->type == JSON_STRING) ? mv->str_val : "";
    const char *base_url = (bv && bv->type == JSON_STRING) ? bv->str_val : "";
    apa_buf b;


    apa_binit(&b);
    apa_bputs(&b, model ? model : "");
    apa_bputc(&b, '@');
    {
        size_t len = base_url ? strlen(base_url) : 0;
        while (len > 0 && base_url[len - 1] == '/') len--;
        apa_bputn(&b, base_url ? base_url : "", len);
    }
    {
        char *text = apa_btake(&b);
        char *out = apa_dump_str(text);
        free(text);
        return out;
    }
}

/* ================================================================
 *  6. key_has_secret_keyword
 *     (redact.py:_key_has_secret_keyword)
 * ================================================================ */

static bool apa_is_alpha(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static bool apa_is_upper(unsigned char c) { return c >= 'A' && c <= 'Z'; }
static bool apa_is_lower(unsigned char c) { return c >= 'a' && c <= 'z'; }

static bool apa_is_word(unsigned char c)
{
    return apa_is_alpha(c) || (c >= '0' && c <= '9') || c == '_';
}

static bool apa_word_start(const char *s, size_t i)
{
    size_t len = strlen(s);
    unsigned char prev, cur;

    if (i == 0) return true;
    prev = (unsigned char)s[i - 1];
    cur = (unsigned char)s[i];
    if (!apa_is_alpha(prev) || (apa_is_upper(cur) && apa_is_lower(prev))) return true;
    return apa_is_upper(cur) && apa_is_upper(prev) && i + 1 < len &&
           apa_is_lower((unsigned char)s[i + 1]);
}

static bool apa_word_end_rec(const char *s, size_t j, size_t len, bool allow_plural)
{
    unsigned char cur;

    if (j >= len) return true;
    cur = (unsigned char)s[j];
    if (!apa_is_alpha(cur) ||
        (apa_is_upper(cur) && j > 0 && apa_is_lower((unsigned char)s[j - 1])))
        return true;
    return allow_plural && (cur == 's' || cur == 'S') &&
           apa_word_end_rec(s, j + 1, len, false);
}

static bool apa_word_end(const char *s, size_t j)
{
    return apa_word_end_rec(s, j, strlen(s), true);
}

static size_t apa_match_key_keyword(const char *s, size_t i)
{
    static const char *const heads[] = {"api", "auth", "access", "refresh", "session", "secret"};
    static const char *const tails[] = {"key", "token"};
    static const char *const singles[] =
        {"token", "secret", "passwd", "password", "pass", "pw", "credential", "auth", "key"};
    const char *p = s + i;

    for (size_t h = 0; h < sizeof(heads) / sizeof(heads[0]); h++) {
        if (!apa_prefix_ci(p, heads[h])) continue;
        const char *q = p + strlen(heads[h]);
        if (*q == ' ' || *q == '_' || *q == '.' || *q == '-') q++;
        for (size_t t = 0; t < sizeof(tails) / sizeof(tails[0]); t++) {
            if (apa_prefix_ci(q, tails[t]))
                return (size_t)(q - p) + strlen(tails[t]);
        }
    }
    for (size_t k = 0; k < sizeof(singles) / sizeof(singles[0]); k++) {
        if (apa_prefix_ci(p, singles[k])) return strlen(singles[k]);
    }
    return 0;
}

static bool apa_has_word_bounded_keyword(const char *key)
{
    size_t i = 0, len = strlen(key);

    while (i < len) {
        size_t m = apa_match_key_keyword(key, i);
        if (m) {
            if (apa_word_start(key, i) && apa_word_end(key, i + m)) return true;
            i += m;
        } else {
            i++;
        }
    }
    return false;
}

static bool apa_has_password_keyword(const char *key)
{
    size_t i = 0, len = strlen(key);

    while (i < len) {
        size_t m = 0;
        if (apa_prefix_ci(key + i, "passwd")) m = 6;
        else if (apa_prefix_ci(key + i, "password")) m = 8;
        if (m) {
            if (apa_word_end(key, i + m)) return true;
            i += m;
        } else {
            i++;
        }
    }
    return false;
}

static char *apa_strip_dq(const char *s)
{
    const char *p = s ? s : "";
    size_t len;
    char *out;

    while (*p == '"' || *p == '\'') p++;
    len = strlen(p);
    while (len > 0 && (p[len - 1] == '"' || p[len - 1] == '\'')) len--;
    out = (char *)malloc(len + 1);
    if (!out) return NULL;
    memcpy(out, p, len);
    out[len] = '\0';
    return out;
}

static bool apa_is_glued_credential_env(const char *key)
{
    char *trimmed;
    bool hit;

    if (!key) return false;
    trimmed = apa_strip_dq(key);
    if (!trimmed) return false;
    hit = apa_ieq(trimmed, "PGPASSWORD") || apa_ieq(trimmed, "MYSQL_PWD") ||
          apa_ieq(trimmed, "SSHPASS");
    free(trimmed);
    return hit;
}

/* PoP: key_has_secret_keyword @ agent/redact.py:_key_has_secret_keyword */
/* fx = {"key": str} or the key itself -> bool. */
char *key_has_secret_keyword(const json_t *fx)
{
    const json_t *kv = apa_arg(fx, "key", "value", 0);
    const char *key = (kv && kv->type == JSON_STRING) ? kv->str_val : NULL;
    bool hit = false;


    if (key)
        hit = apa_has_word_bounded_keyword(key) || apa_has_password_keyword(key) ||
              apa_is_glued_credential_env(key);
    return apa_dump_bool(hit);
}

/* ================================================================
 *  7. wc_shellhook
 *     (shell_hooks.py:_record_approval)
 * ================================================================ */

static char *apa_utc_iso(time_t t)
{
    struct tm tmv;
    struct tm *tmp = gmtime(&t);
    char buf[64];

    if (!tmp) return NULL;
    tmv = *tmp;
    snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02dZ",
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
             tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    return strdup(buf);
}

static char **apa_split_tokens(const char *s, int *out_n)
{
    char **v = NULL;
    int n = 0, cap = 0;
    size_t i = 0, len = s ? strlen(s) : 0;

    while (i < len) {
        apa_buf b;
        char quote = 0;

        while (i < len && isspace((unsigned char)s[i])) i++;
        if (i >= len) break;
        apa_binit(&b);
        while (i < len) {
            char ch = s[i];
            if (quote) {
                i++;
                if (ch == quote) { quote = 0; continue; }
                apa_bputc(&b, ch);
            } else if (ch == '\'' || ch == '"') {
                quote = ch;
                i++;
            } else if (isspace((unsigned char)ch)) {
                break;
            } else {
                apa_bputc(&b, ch);
                i++;
            }
        }
        if (n == cap) {
            int ncap = cap ? cap * 2 : 8;
            char **nv = (char **)realloc(v, (size_t)ncap * sizeof *nv);
            if (!nv) { apa_bfree(&b); break; }
            v = nv;
            cap = ncap;
        }
        v[n++] = apa_btake(&b);
    }
    if (out_n) *out_n = n;
    return v;
}

static void apa_free_tokens(char **v, int n)
{
    if (!v) return;
    for (int i = 0; i < n; i++) free(v[i]);
    free(v);
}

static const char *const apa_script_extensions[] = {
    ".sh", ".bash", ".zsh", ".fish", ".py", ".pyw", ".rb",
    ".pl", ".lua", ".js", ".mjs", ".cjs", ".ts"
};

static bool apa_endswith_ci(const char *s, const char *suffix)
{
    size_t ns = s ? strlen(s) : 0, nf = suffix ? strlen(suffix) : 0;
    if (ns < nf) return false;
    return apa_ieq(s + ns - nf, suffix);
}

static char *apa_command_script_path(const char *command)
{
    char **parts;
    int n = 0, i;
    char *pick = NULL;

    parts = apa_split_tokens(command, &n);
    if (!parts || n == 0) {
        apa_free_tokens(parts, n);
        return apa_dup(command ? command : "");
    }
    for (i = 0; i < n && !pick; i++)
        for (size_t e = 0; e < sizeof(apa_script_extensions) / sizeof(apa_script_extensions[0]); e++)
            if (apa_endswith_ci(parts[i], apa_script_extensions[e])) {
                pick = apa_dup(parts[i]);
                break;
            }
    for (i = 0; i < n && !pick; i++)
        if (strchr(parts[i], '/') || parts[i][0] == '~') pick = apa_dup(parts[i]);
    if (!pick) pick = apa_dup(parts[0]);
    apa_free_tokens(parts, n);
    return pick;
}

static char *apa_expanduser(const char *path)
{
    const char *home;
    apa_buf b;

    if (!path) return NULL;
    if (path[0] != '~') return apa_dup(path);
    home = getenv("HOME");
    if (!home || !*home) home = getenv("USERPROFILE");
    if (!home || !*home) return apa_dup(path);
    if (path[1] == '\0') return apa_dup(home);
    if (path[1] != '/') return apa_dup(path);
    apa_binit(&b);
    apa_bputs(&b, home);
    apa_bputc(&b, '/');
    apa_bputs(&b, path + 2);
    return apa_btake(&b);
}

static char *apa_script_mtime_iso(const char *command)
{
    char *raw = apa_command_script_path(command);
    char *path = apa_expanduser(raw);
    struct stat st;
    char *out;

    free(raw);
    if (!path) return NULL;
    if (stat(path, &st) != 0) {
        free(path);
        return NULL;
    }
    free(path);
    out = apa_utc_iso((time_t)st.st_mtime);
    return out;
}

static bool apa_entry_matches(const json_t *e, const char *event, const char *command)
{
    if (!e || e->type != JSON_OBJECT) return false;
    if (event) {
        const json_t *ev = json_obj_get(e, "event");
        if (!ev || ev->type != JSON_STRING) return false;
        if (strcmp(ev->str_val ? ev->str_val : "", event) != 0) return false;
    }
    {
        const json_t *cmd = json_obj_get(e, "command");
        if (!cmd || cmd->type != JSON_STRING) return false;
        return strcmp(cmd->str_val ? cmd->str_val : "", command ? command : "") == 0;
    }
}

/* PoP: wc_shellhook @ agent/shell_hooks.py:_record_approval */
/* fx = {"event": str|null, "command": str, "approvals": [...]} -> new approvals array. */
char *wc_shellhook(const json_t *fx)
{
    const json_t *ev = apa_arg(fx, "event", NULL, 0);
    const json_t *cmd = apa_arg(fx, "command", NULL, 1);
    const json_t *approvals = apa_arg(fx, "approvals", NULL, 2);
    const char *event = (ev && ev->type == JSON_STRING) ? ev->str_val : NULL;
    const char *command = (cmd && cmd->type == JSON_STRING) ? cmd->str_val : NULL;
    json_t *out = json_array();
    json_t *entry;
    char *approved_at;
    char *mtime;


    if (!out) return apa_dump_null();

    if (approvals && approvals->type == JSON_ARRAY) {
        for (size_t i = 0; i < approvals->c.count; i++) {
            const json_t *e = approvals->c.items[i];
            if (apa_entry_matches(e, event, command)) continue;
            json_append(out, json_copy(e));
        }
    }

    approved_at = apa_utc_iso(time(NULL));
    mtime = apa_script_mtime_iso(command);
    entry = json_object();
    if (entry) {
        json_set(entry, "event", json_string(event ? event : ""));
        json_set(entry, "command", json_string(command ? command : ""));
        json_set(entry, "approved_at", approved_at ? json_string(approved_at) : json_null());
        json_set(entry, "script_mtime_at_approval", mtime ? json_string(mtime) : json_null());
        json_append(out, entry);
    }
    free(approved_at);
    free(mtime);

    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}

/* ================================================================
 *  8. equivalent_needles
 *     (verification_evidence.py:_equivalent_needles)
 * ================================================================ */

struct apa_cands {
    char ***lists;
    int    *lens;
    size_t  n;
    size_t  cap;
};

static bool apa_cand_push(struct apa_cands *c, const char *const *words, int count)
{
    char **list;

    if (c->n == c->cap) {
        size_t cap = c->cap ? c->cap * 2 : 8;
        char ***nl = (char ***)realloc(c->lists, cap * sizeof *nl);
        int *lens = (int *)realloc(c->lens, cap * sizeof *lens);
        if (!nl || !lens) {
            free(nl);
            free(lens);
            return false;
        }
        c->lists = nl;
        c->lens = lens;
        c->cap = cap;
    }
    list = (char **)calloc((size_t)count + 1, sizeof *list);
    if (!list) return false;
    for (int i = 0; i < count; i++) list[i] = apa_dup(words[i]);
    c->lists[c->n] = list;
    c->lens[c->n] = count;
    c->n++;
    return true;
}

static void apa_cands_free(struct apa_cands *c)
{
    for (size_t i = 0; i < c->n; i++) {
        if (!c->lists[i]) continue;
        for (int k = 0; k < c->lens[i]; k++) free(c->lists[i][k]);
        free(c->lists[i]);
    }
    free(c->lists);
    free(c->lens);
    c->lists = NULL;
    c->lens = NULL;
    c->n = c->cap = 0;
}

/* PoP: equivalent_needles @ agent/verification_evidence.py:_equivalent_needles */
/* fx = {"needle": [str, ...]} or the needle array -> [[str], ...]. */
char *equivalent_needles(const json_t *fx)
{
    static const char *const pytest1[] = {"python", "-m", "pytest"};
    static const char *const pytest2[] = {"python3", "-m", "pytest"};
    static const char *const pytest3[] = {"uv", "run", "pytest"};
    static const char *const pytest4[] = {"poetry", "run", "pytest"};
    static const char *const pytest5[] = {"pipenv", "run", "pytest"};
    const json_t *needle = apa_arg(fx, "needle", "value", 0);
    struct apa_cands c;
    json_t *out;
    bool ok = false;

    c.lists = NULL;
    c.lens = NULL;
    c.n = 0;
    c.cap = 0;

    out = json_array();
    if (!out) return apa_dump_null();

    if (needle && needle->type == JSON_ARRAY && needle->c.count > 0) {
        size_t n = needle->c.count;
        const char **words = (const char **)calloc(n + 1, sizeof *words);
        if (words) {
            for (size_t i = 0; i < n; i++) {
                const json_t *w = needle->c.items[i];
                words[i] = (w && w->type == JSON_STRING) ? w->str_val : "";
            }
            ok = apa_cand_push(&c, words, (int)n);
            if (ok && n >= 3 && strcmp(words[1], "run") == 0) {
                const char *pair[2];
                if (strcmp(words[0], "npm") == 0 || strcmp(words[0], "pnpm") == 0 ||
                    strcmp(words[0], "yarn") == 0 || strcmp(words[0], "bun") == 0) {
                    pair[0] = words[0];
                    pair[1] = words[2];
                    ok = apa_cand_push(&c, pair, 2);
                }
            }
            if (ok && n == 1 && strchr(words[0], '/')) {
                const char *bashf[2] = {"bash", words[0]};
                const char *shf[2] = {"sh", words[0]};
                ok = apa_cand_push(&c, bashf, 2) && apa_cand_push(&c, shf, 2);
            }
            if (ok && n == 1 && strcmp(words[0], "pytest") == 0) {
                ok = apa_cand_push(&c, pytest1, 3) && apa_cand_push(&c, pytest2, 3) &&
                     apa_cand_push(&c, pytest3, 3) && apa_cand_push(&c, pytest4, 3) &&
                     apa_cand_push(&c, pytest5, 3);
            }
            free(words);
        }
    }

    if (ok) {
        for (size_t i = 0; i < c.n; i++) {
            json_t *row = json_array();
            for (int k = 0; k < c.lens[i]; k++)
                json_append(row, json_string(c.lists[i][k] ? c.lists[i][k] : ""));
            json_append(out, row);
        }
    }
    apa_cands_free(&c);

    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}

/* ================================================================
 *  9. parse_money
 *     (billing_view.py:parse_money)
 * ================================================================ */

static char *apa_decimal_canonical(const char *text)
{
    const char *p = text;
    bool neg = false;
    bool dot = false;
    bool any_digit = false;
    bool exp_neg = false;
    long e = 0;
    size_t frac = 0;
    apa_buf digits;
    char *result = NULL;

    if (*p == '+' || *p == '-') {
        neg = (*p == '-');
        p++;
    }
    if (apa_prefix_ci(p, "infinity") && p[8] == '\0')
        return strdup(neg ? "-Infinity" : "Infinity");
    if (apa_prefix_ci(p, "inf") && p[3] == '\0')
        return strdup(neg ? "-Infinity" : "Infinity");
    if (apa_prefix_ci(p, "nan") && p[3] == '\0')
        return strdup(neg ? "-NaN" : "NaN");

    apa_binit(&digits);
    while (*p) {
        if (isdigit((unsigned char)*p)) {
            apa_bputc(&digits, *p);
            if (dot) frac++;
            any_digit = true;
            p++;
        } else if (*p == '.' && !dot) {
            dot = true;
            p++;
        } else {
            break;
        }
    }
    if (!any_digit) { apa_bfree(&digits); return NULL; }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') { exp_neg = (*p == '-'); p++; }
        if (!isdigit((unsigned char)*p)) { apa_bfree(&digits); return NULL; }
        while (isdigit((unsigned char)*p)) {
            if (e < 100000000L) e = e * 10 + (*p - '0');
            p++;
        }
        if (exp_neg) e = -e;
    }
    if (*p) { apa_bfree(&digits); return NULL; }

    {
        long exp = e - (long)frac;
        size_t lead = 0, nd;
        const char *d;
        long adjusted;
        apa_buf out;

        while (lead + 1 < digits.len && digits.p[lead] == '0') lead++;
        nd = digits.len - lead;
        d = digits.p + lead;
        adjusted = exp + (long)nd - 1;

        apa_binit(&out);
        if (neg) apa_bputc(&out, '-');
        if (exp <= 0 && adjusted >= -6) {
            if (exp == 0) {
                apa_bputn(&out, d, nd);
            } else {
                long point = (long)nd + exp;
                if (point > 0) {
                    apa_bputn(&out, d, (size_t)point);
                    apa_bputc(&out, '.');
                    apa_bputn(&out, d + point, nd - (size_t)point);
                } else {
                    apa_bputs(&out, "0.");
                    for (long i = 0; i < -point; i++) apa_bputc(&out, '0');
                    apa_bputn(&out, d, nd);
                }
            }
        } else {
            char eb[32];
            apa_bputc(&out, d[0]);
            if (nd > 1) {
                apa_bputc(&out, '.');
                apa_bputn(&out, d + 1, nd - 1);
            }
            apa_bputc(&out, 'E');
            apa_bputc(&out, adjusted < 0 ? '-' : '+');
            snprintf(eb, sizeof eb, "%ld", adjusted < 0 ? -adjusted : adjusted);
            apa_bputs(&out, eb);
        }
        result = apa_btake(&out);
        apa_bfree(&digits);
    }
    return result;
}

/* PoP: parse_money @ agent/billing_view.py:parse_money */
/* fx = {"value": any} or the value itself -> canonical decimal string or null. */
char *parse_money(const json_t *fx)
{
    const json_t *value = apa_arg(fx, "value", NULL, 0);
    char *raw = NULL;
    char *trimmed;
    char *clean;
    char *out;
    size_t n, j = 0;


    if (!value || value->type == JSON_NULL) return apa_dump_null();
    if (value->type == JSON_STRING) raw = apa_dup(value->str_val ? value->str_val : "");
    else raw = apa_py_str(value);
    if (!raw) return apa_dump_null();
    trimmed = apa_strip(raw);
    free(raw);
    if (!trimmed || !trimmed[0]) { free(trimmed); return apa_dump_null(); }

    n = strlen(trimmed);
    clean = (char *)malloc(n + 1);
    if (!clean) { free(trimmed); return apa_dump_null(); }
    for (size_t i = 0; i < n; i++)
        if (trimmed[i] != '_') clean[j++] = trimmed[i];
    clean[j] = '\0';
    free(trimmed);

    out = apa_decimal_canonical(clean);
    free(clean);
    if (!out) return apa_dump_null();
    {
        char *dump = apa_dump_str(out);
        free(out);
        return dump;
    }
}

/* ================================================================
 *  10. status_code_from_value
 *      (chat_completion_helpers.py:_status_code_from_value)
 * ================================================================ */

/* PoP: status_code_from_value @ agent/chat_completion_helpers.py:_status_code_from_value */
/* fx = {"value": any} or the value itself -> int or null. */
char *status_code_from_value(const json_t *fx)
{
    const json_t *value = apa_arg(fx, "value", NULL, 0);
    int code = -1;


    if (!value) return apa_dump_null();
    if (value->type == JSON_NUMBER) {
        if (value->int_lit && value->num_val == floor(value->num_val) &&
            value->num_val >= 100.0 && value->num_val < 600.0)
            code = (int)value->num_val;
    } else if (value->type == JSON_STRING && value->str_val) {
        const char *s = value->str_val;
        size_t len = strlen(s);
        for (size_t i = 0; i + 2 < len; i++) {
            bool before_word, after_word;
            if (s[i] < '1' || s[i] > '5') continue;
            if (!isdigit((unsigned char)s[i + 1]) || !isdigit((unsigned char)s[i + 2])) continue;
            before_word = (i > 0) && apa_is_word((unsigned char)s[i - 1]);
            after_word = (i + 3 < len) && apa_is_word((unsigned char)s[i + 3]);
            if (!before_word && !after_word) {
                code = (s[i] - '0') * 100 + (s[i + 1] - '0') * 10 + (s[i + 2] - '0');
                break;
            }
        }
    }
    if (code < 0) return apa_dump_null();
    return apa_dump_int(code);
}

/* ================================================================
 *  11. estimate_chunk_bytes
 *      (chat_completion_helpers.py:_estimate_chunk_bytes)
 * ================================================================ */

static long apa_str_len_field(const json_t *obj, const char *key)
{
    const json_t *v = (obj && obj->type == JSON_OBJECT) ? json_obj_get(obj, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return (long)strlen(v->str_val);
    return 0;
}

/* PoP: estimate_chunk_bytes @ agent/chat_completion_helpers.py:_estimate_chunk_bytes */
/* fx = {"chunk": object} or the chunk itself -> int. */
char *estimate_chunk_bytes(const json_t *fx)
{
    const json_t *chunk = apa_arg(fx, "chunk", "value", 0);
    const json_t *choices = (chunk && chunk->type == JSON_OBJECT)
                                ? json_obj_get(chunk, "choices") : NULL;
    long size = 40;


    if (apa_truthy(choices)) {
        const json_t *first = (choices->type == JSON_ARRAY && choices->c.count > 0)
                                  ? choices->c.items[0] : NULL;
        const json_t *delta = (first && first->type == JSON_OBJECT)
                                  ? json_obj_get(first, "delta") : NULL;
        if (delta) {
            size += apa_str_len_field(delta, "content");
            size += apa_str_len_field(delta, "reasoning_content");
            size += apa_str_len_field(delta, "reasoning");
            if (delta->type == JSON_OBJECT) {
                const json_t *tcs = json_obj_get(delta, "tool_calls");
                if (tcs && tcs->type == JSON_ARRAY) {
                    for (size_t i = 0; i < tcs->c.count; i++) {
                        const json_t *tc = tcs->c.items[i];
                        const json_t *fn = (tc && tc->type == JSON_OBJECT)
                                               ? json_obj_get(tc, "function") : NULL;
                        if (!fn) continue;
                        size += apa_str_len_field(fn, "arguments");
                        size += apa_str_len_field(fn, "name");
                    }
                }
            }
        }
    } else {
        const json_t *delta = (chunk && chunk->type == JSON_OBJECT)
                                  ? json_obj_get(chunk, "delta") : NULL;
        if (delta) {
            size += apa_str_len_field(delta, "text");
            size += apa_str_len_field(delta, "partial_json");
        }
    }
    return apa_dump_int(size);
}

/* ================================================================
 *  12. append_text_to_content
 *      (context_compressor.py:_append_text_to_content)
 * ================================================================ */

/* PoP: append_text_to_content @ agent/context_compressor.py:_append_text_to_content */
/* fx = {"content": any, "text": str, "prepend": bool} -> content value. */
char *append_text_to_content(const json_t *fx)
{
    const json_t *content = apa_arg(fx, "content", NULL, 0);
    const json_t *tv = apa_arg(fx, "text", NULL, 1);
    const json_t *pv = apa_arg(fx, "prepend", NULL, 2);
    const char *text = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
    bool prepend = apa_truthy(pv) != 0;
    json_t *result;


    if (!content || content->type == JSON_NULL) {
        result = json_string(text);
    } else if (content->type == JSON_ARRAY) {
        json_t *out = json_array();
        json_t *block = json_object();
        if (!out || !block) {
            if (out) json_free(out);
            if (block) json_free(block);
            return apa_dump_null();
        }
        json_set(block, "type", json_string("text"));
        json_set(block, "text", json_string(text));
        if (prepend) {
            json_append(out, block);
            for (size_t i = 0; i < content->c.count; i++)
                json_append(out, json_copy(content->c.items[i]));
        } else {
            for (size_t i = 0; i < content->c.count; i++)
                json_append(out, json_copy(content->c.items[i]));
            json_append(out, block);
        }
        result = out;
    } else {
        char *rendered = (content->type == JSON_STRING)
                             ? apa_dup(content->str_val ? content->str_val : "")
                             : apa_py_str(content);
        apa_buf b;
        char *joined;

        apa_binit(&b);
        if (prepend) {
            apa_bputs(&b, text);
            apa_bputs(&b, rendered);
        } else {
            apa_bputs(&b, rendered);
            apa_bputs(&b, text);
        }
        joined = apa_btake(&b);
        free(rendered);
        result = json_string(joined);
        free(joined);
    }

    {
        char *dump = apa_dump(result);
        json_free(result);
        return dump;
    }
}

/* ================================================================
 *  13. cc1313_split_shell_words_json
 *      (display.py:_split_shell_words)
 * ================================================================ */

/* PoP: cc1313_split_shell_words_json @ agent/display.py:_split_shell_words */
/* fx = {"segment": str} or the segment itself -> array of words. */
char *cc1313_split_shell_words_json(const json_t *fx)
{
    const json_t *sv = apa_arg(fx, "segment", "value", 0);
    const char *s = (sv && sv->type == JSON_STRING) ? sv->str_val : "";
    json_t *arr = json_array();
    apa_buf cur;
    char quote = 0;


    if (!arr) return apa_dump_null();
    apa_binit(&cur);
    for (size_t i = 0; s[i]; i++) {
        char ch = s[i];
        bool quoted;

        if (quote) {
            quoted = true;
            if (ch == quote && (i == 0 || s[i - 1] != '\\')) quote = 0;
        } else if (ch == '\'' || ch == '"') {
            quote = ch;
            quoted = true;
        } else {
            quoted = false;
        }
        if (!quoted && isspace((unsigned char)ch)) {
            if (cur.len > 0) {
                char *word = apa_btake(&cur);
                json_append(arr, json_string(word));
                free(word);
            }
            continue;
        }
        apa_bputc(&cur, ch);
    }
    if (cur.len > 0) {
        char *word = apa_btake(&cur);
        json_append(arr, json_string(word));
        free(word);
    }
    apa_bfree(&cur);
    {
        char *dump = apa_dump(arr);
        json_free(arr);
        return dump;
    }
}

/* ================================================================
 *  14. classify_gateway_error
 *      (monitoring/gateway_health.py:classify_gateway_error)
 * ================================================================ */

/* PoP: classify_gateway_error @ agent/monitoring/gateway_health.py:classify_gateway_error */
/* fx = {"raw": any} or the raw value -> bounded error class string. */
char *classify_gateway_error(const json_t *fx)
{
    const json_t *rv = apa_arg(fx, "raw", "value", 0);
    char *s = NULL;
    const char *label = "unknown";


    if (rv && rv->type == JSON_STRING) s = apa_lower_copy(rv->str_val ? rv->str_val : "");
    else if (rv && rv->type != JSON_NULL) {
        char *tmp = apa_py_str(rv);
        s = apa_lower_copy(tmp ? tmp : "");
        free(tmp);
    } else {
        s = apa_dup("");
    }
    if (!s) s = apa_dup("");

    if (strstr(s, "auth") || strstr(s, "token") || strstr(s, "unauthorized") ||
        strstr(s, "forbidden") || strstr(s, "401") || strstr(s, "403")) {
        label = "auth_failed";
    } else if (strstr(s, "rate") && strstr(s, "limit")) {
        label = "rate_limited";
    } else if (strstr(s, "timeout") || strstr(s, "timed out")) {
        label = "timeout";
    } else if (strstr(s, "network") || strstr(s, "connection") || strstr(s, "dns") ||
               strstr(s, "socket") || strstr(s, "connect call failed") ||
               strstr(s, "failed to connect") || strstr(s, "cannot connect") ||
               strstr(s, "unreachable") || strstr(s, "name resolution")) {
        label = "network_error";
    } else if (strstr(s, "config") || strstr(s, "missing") || strstr(s, "invalid")) {
        label = "invalid_config";
    } else if (strstr(s, "startup")) {
        label = "startup_failed";
    } else if (strstr(s, "fatal")) {
        label = "platform_fatal";
    }
    free(s);
    return apa_dump_str(label);
}

/* ================================================================
 *  15. resolve_inference_base_url
 *      (image_routing.py:_resolve_inference_base_url)
 * ================================================================ */

/* Runtime main base-URL accessor from auxiliary_client.c. */
extern const char *get_runtime_main_base_url(void);

static char *apa_strip_dup(const char *s)
{
    return apa_strip(s ? s : "");
}

/* PoP: resolve_inference_base_url @ agent/image_routing.py:_resolve_inference_base_url */
/* fx = {"cfg": object|null, "provider": str} -> base URL string ("" if none). */
char *resolve_inference_base_url(const json_t *fx)
{
    const json_t *cfg = apa_arg(fx, "cfg", NULL, 0);
    const json_t *pv = apa_arg(fx, "provider", NULL, 1);
    const char *provider = (pv && pv->type == JSON_STRING) ? pv->str_val : NULL;
    char *requested = provider ? apa_lower_copy(provider) : apa_dup("");
    char *result = NULL;


    if (!requested) requested = apa_dup("");

    /* Singleton runtime resolver config accessor (slermes_config.c). */

    if (!cfg || cfg->type != JSON_OBJECT) {
        const char *runtime = get_runtime_main_base_url();
        char *rt = apa_strip_dup(runtime);
        if (rt && rt[0]) { free(requested); return apa_dump_str(rt); }
        free(rt);
        free(requested);
        return apa_dump_str("");
    }

    {
        const json_t *model_cfg = json_obj_get(cfg, "model");
        const char *config_provider_raw = NULL;
        if (model_cfg && model_cfg->type == JSON_OBJECT) {
            const json_t *mp = json_obj_get(model_cfg, "provider");
            if (mp && mp->type == JSON_STRING) config_provider_raw = mp->str_val;
        }

        /* runtime_ok: no provider requested, or the runtime provider matches. */
        {
            const char *runtime = get_runtime_main_base_url();
            char *rt = apa_strip_dup(runtime);
            bool runtime_ok;
            if (!requested[0]) runtime_ok = true;
            else {
                char *cpr = apa_lower_copy(config_provider_raw ? config_provider_raw : "");
                runtime_ok = cpr && strcmp(requested, cpr) == 0;
                free(cpr);
            }
            if (runtime_ok && rt[0]) {
                free(requested);
                return apa_dump_str(rt);
            }
            free(rt);
        }

        /* model.base_url */
        if (model_cfg && model_cfg->type == JSON_OBJECT) {
            const json_t *bu = json_obj_get(model_cfg, "base_url");
            if (bu && bu->type == JSON_STRING) {
                char *b = apa_strip_dup(bu->str_val);
                if (b[0]) result = b; else free(b);
            }
        }

        /* providers[candidate].base_url and custom_providers[].base_url */
        if (!result) {
            char *cands[8];
            int ncands = 0;
            const char *inputs[2];
            int ninputs = 0;
            char *prov_stripped = apa_strip_dup(provider);
            char *config_provider = apa_strip_dup(config_provider_raw);

            if (prov_stripped[0]) inputs[ninputs++] = prov_stripped;
            if (config_provider[0]) inputs[ninputs++] = config_provider;

            for (int i = 0; i < ninputs; i++) {
                const char *p = inputs[i];
                bool dup = false;
                for (int k = 0; k < ncands; k++)
                    if (strcmp(cands[k], p) == 0) { dup = true; break; }
                if (!dup && ncands < 8) cands[ncands++] = apa_dup(p);
                if (strncmp(p, "custom:", 7) == 0) {
                    const char *bare = p + 7;
                    dup = false;
                    for (int k = 0; k < ncands; k++)
                        if (strcmp(cands[k], bare) == 0) { dup = true; break; }
                    if (!dup && ncands < 8) cands[ncands++] = apa_dup(bare);
                } else {
                    apa_buf b;
                    char *withpfx;
                    apa_binit(&b);
                    apa_bputs(&b, "custom:");
                    apa_bputs(&b, p);
                    withpfx = apa_btake(&b);
                    dup = false;
                    for (int k = 0; k < ncands; k++)
                        if (strcmp(cands[k], withpfx) == 0) { dup = true; break; }
                    if (!dup && ncands < 8) cands[ncands++] = withpfx;
                    else free(withpfx);
                }
            }

            {
                const json_t *providers_cfg = json_obj_get(cfg, "providers");
                if (providers_cfg && providers_cfg->type == JSON_OBJECT) {
                    for (int i = 0; i < ncands && !result; i++) {
                        const json_t *entry = json_obj_get(providers_cfg, cands[i]);
                        if (entry && entry->type == JSON_OBJECT) {
                            const json_t *bu = json_obj_get(entry, "base_url");
                            if (bu && bu->type == JSON_STRING) {
                                char *b = apa_strip_dup(bu->str_val);
                                if (b[0]) result = b; else free(b);
                            }
                        }
                    }
                }
            }
            if (!result) {
                const json_t *custom = json_obj_get(cfg, "custom_providers");
                if (custom && custom->type == JSON_ARRAY) {
                    for (size_t e = 0; e < custom->c.count && !result; e++) {
                        const json_t *entry = custom->c.items[e];
                        if (!entry || entry->type != JSON_OBJECT) continue;
                        const json_t *nm = json_obj_get(entry, "name");
                        char *entry_name = apa_strip_dup(
                            (nm && nm->type == JSON_STRING) ? nm->str_val : "");
                        char *entry_lower = apa_lower_copy(entry_name);
                        bool match = false;
                        for (int i = 0; i < ncands; i++) {
                            if (strcmp(entry_name, cands[i]) == 0) { match = true; break; }
                            char *cl = apa_lower_copy(cands[i]);
                            if (cl && strcmp(entry_lower, cl) == 0) match = true;
                            free(cl);
                            if (match) break;
                        }
                        if (match) {
                            const json_t *bu = json_obj_get(entry, "base_url");
                            if (bu && bu->type == JSON_STRING) {
                                char *b = apa_strip_dup(bu->str_val);
                                if (b[0]) result = b; else free(b);
                            }
                        }
                        free(entry_name);
                        free(entry_lower);
                    }
                }
            }

            for (int i = 0; i < ncands; i++) free(cands[i]);
            free(prov_stripped);
            free(config_provider);
        }
    }

    free(requested);
    if (!result) return apa_dump_str("");
    {
        char *out = apa_dump_str(result);
        free(result);
        return out;
    }
}

/* ================================================================
 *  16. session_called_kanban_terminal
 *      (kanban_stop.py:session_called_kanban_terminal)
 * ================================================================ */

static bool apa_is_terminal_kanban(const char *name)
{
    static const char *const tools[] = {
        "kanban_complete", "kanban_request_review", "kanban_block",
        "kanban_request_changes", "kanban_schedule", NULL
    };

    if (!name) return false;
    for (int i = 0; tools[i]; i++)
        if (strcmp(name, tools[i]) == 0) return true;
    return false;
}

static char *apa_tool_call_name(const json_t *tc)
{
    if (!tc || tc->type != JSON_OBJECT) return apa_dup("");
    {
        const json_t *fn = json_obj_get(tc, "function");
        if (fn && fn->type == JSON_OBJECT) {
            const json_t *n = json_obj_get(fn, "name");
            if (n && n->type == JSON_STRING && n->str_val && n->str_val[0])
                return apa_dup(n->str_val);
        }
    }
    {
        const json_t *n = json_obj_get(tc, "name");
        if (n && n->type == JSON_STRING && n->str_val && n->str_val[0])
            return apa_dup(n->str_val);
    }
    return apa_dup("");
}

/* PoP: session_called_kanban_terminal @ agent/kanban_stop.py:session_called_kanban_terminal */
/* fx = {"messages": [...]} or the messages array -> bool. */
char *session_called_kanban_terminal(const json_t *fx)
{
    const json_t *messages = apa_arg(fx, "messages", "value", 0);
    bool found = false;


    if (messages && messages->type == JSON_ARRAY) {
        for (size_t i = 0; i < messages->c.count && !found; i++) {
            const json_t *msg = messages->c.items[i];
            if (!msg || msg->type != JSON_OBJECT) continue;
            const char *role = json_get_str(msg, "role", "");
            if (strcmp(role, "assistant") == 0) {
                const json_t *tcs = json_obj_get(msg, "tool_calls");
                if (tcs && tcs->type == JSON_ARRAY) {
                    for (size_t k = 0; k < tcs->c.count; k++) {
                        char *nm = apa_tool_call_name(tcs->c.items[k]);
                        bool hit = apa_is_terminal_kanban(nm);
                        free(nm);
                        if (hit) { found = true; break; }
                    }
                }
            } else if (strcmp(role, "tool") == 0) {
                const json_t *nv = json_obj_get(msg, "name");
                const char *name = (nv && nv->type == JSON_STRING && nv->str_val)
                                       ? nv->str_val : "";
                if (apa_is_terminal_kanban(name)) found = true;
            }
        }
    }
    return apa_dump_bool(found);
}

/* ================================================================
 *  17. _compression_config_claims_fast_lane
 *      (auxiliary_client.py:_compression_config_claims_fast_lane)
 * ================================================================ */

static bool apa_non_reasoning_claim(const json_t *re)
{
    if (!re || re->type == JSON_NULL) return false;
    if (re->type == JSON_BOOL) return !re->bool_val;
    if (re->type == JSON_STRING) {
        char *s = apa_strip(re->str_val ? re->str_val : "");
        char *low = s ? apa_lower_copy(s) : apa_dup("");
        bool hit = low && (strcmp(low, "none") == 0 || strcmp(low, "false") == 0 ||
                           strcmp(low, "disabled") == 0 || strcmp(low, "off") == 0 ||
                           strcmp(low, "0") == 0);
        free(s);
        free(low);
        return hit;
    }
    if (re->type == JSON_OBJECT) {
        const json_t *en = json_obj_get(re, "enabled");
        return en && en->type == JSON_BOOL && !en->bool_val;
    }
    return false;
}

/* PoP: _compression_config_claims_fast_lane @ agent/auxiliary_client.py:_compression_config_claims_fast_lane */
/* fx = {"config": object} or the config itself -> bool. */
char *_compression_config_claims_fast_lane(const json_t *fx)
{
    const json_t *config = apa_arg(fx, "config", "value", 0);
    char *provider = NULL;
    char *model = NULL;
    bool non_reasoning = false;
    bool hit = false;


    if (config && config->type == JSON_OBJECT) {
        const json_t *pv = json_obj_get(config, "provider");
        const json_t *mv = json_obj_get(config, "model");
        const json_t *rv = json_obj_get(config, "reasoning_effort");
        provider = apa_strip((pv && pv->type == JSON_STRING) ? pv->str_val : "");
        model = apa_strip((mv && mv->type == JSON_STRING) ? mv->str_val : "");
        if (provider) { char *low = apa_lower_copy(provider); free(provider); provider = low; }
        non_reasoning = apa_non_reasoning_claim(rv);
    } else {
        provider = apa_dup("");
        model = apa_dup("");
    }

    if (provider && model) {
        char *mlow = apa_lower_copy(model);
        hit = provider[0] && strcmp(provider, "auto") != 0 &&
              mlow && mlow[0] && strcmp(mlow, "auto") != 0 && non_reasoning;
        free(mlow);
    }
    free(provider);
    free(model);
    return apa_dump_bool(hit);
}

/* ================================================================
 *  18. _get_bedrock_control_client
 *      (bedrock_adapter.py:_get_bedrock_control_client)
 * ================================================================ */

/* PoP: _get_bedrock_control_client @ agent/bedrock_adapter.py:_get_bedrock_control_client */
/* fx = {"region": str} -> null (no control-plane client in the native build). */
char *_get_bedrock_control_client(const json_t *fx)
{
    (void)fx;
    return apa_dump_null();
}

/* ================================================================
 *  19. _memory_blocks
 *      (context_breakdown.py:_memory_blocks)
 * ================================================================ */

static char *apa_store_format(const json_t *store, const char *which)
{
    if (!store || store->type != JSON_OBJECT) return apa_dup("");
    {
        const json_t *v = json_obj_get(store, which);
        if (v && v->type == JSON_STRING) return apa_dup(v->str_val);
    }
    {
        const json_t *fmt = json_obj_get(store, "format_for_system_prompt");
        if (fmt && fmt->type == JSON_OBJECT) {
            const json_t *v = json_obj_get(fmt, which);
            if (v && v->type == JSON_STRING) return apa_dup(v->str_val);
        }
    }
    return apa_dup("");
}

/* PoP: _memory_blocks @ agent/context_breakdown.py:_memory_blocks */
/* fx = {"agent": object} or the agent object -> [memory_block, user_block]. */
char *_memory_blocks(const json_t *fx)
{
    const json_t *agent = apa_arg(fx, "agent", "value", 0);
    const json_t *store = NULL;
    char *memory_block = apa_dup("");
    char *user_block = apa_dup("");
    json_t *out;


    if (agent && agent->type == JSON_OBJECT) {
        store = json_obj_get(agent, "_memory_store");
        if (store && store->type != JSON_NULL) {
            const json_t *me = json_obj_get(agent, "_memory_enabled");
            const json_t *ue = json_obj_get(agent, "_user_profile_enabled");
            bool memory_enabled = me ? apa_truthy(me) != 0 : true;
            bool user_enabled = ue ? apa_truthy(ue) != 0 : true;
            if (memory_enabled) {
                free(memory_block);
                memory_block = apa_store_format(store, "memory");
            }
            if (user_enabled) {
                free(user_block);
                user_block = apa_store_format(store, "user");
            }
        }
    }

    out = json_array();
    json_append(out, json_string(memory_block ? memory_block : ""));
    json_append(out, json_string(user_block ? user_block : ""));
    free(memory_block);
    free(user_block);
    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}

/* ================================================================
 *  20. cc1317_get_cute_tool_message_json
 *      (display.py:get_cute_tool_message)
 * ================================================================ */

/* PoP: cc1317_get_cute_tool_message_json @ agent/display.py:get_cute_tool_message */
/* fx = {"tool_name": str, "args": object, "duration": number, "result": str|null}
 * -> completed-tool label string; cosmetic failures never escape. */
char *cc1317_get_cute_tool_message_json(const json_t *fx)
{
    const json_t *tn = apa_arg(fx, "tool_name", NULL, 0);
    const json_t *dv = apa_arg(fx, "duration", NULL, 2);
    const char *tool_name = (tn && tn->type == JSON_STRING) ? tn->str_val : "";
    char safe_name[16];
    char duration_buf[32];
    char out[96];


    if (tool_name && tool_name[0]) {
        size_t n = strlen(tool_name);
        if (n > 9) n = 9;
        memcpy(safe_name, tool_name, n);
        safe_name[n] = '\0';
    } else {
        snprintf(safe_name, sizeof safe_name, "%s", "tool");
    }
    if (dv && (dv->type == JSON_NUMBER ||
               (dv->type == JSON_BOOL))) {
        double d = (dv->type == JSON_NUMBER) ? dv->num_val : (dv->bool_val ? 1.0 : 0.0);
        snprintf(duration_buf, sizeof duration_buf, "%.1fs", d);
    } else {
        snprintf(duration_buf, sizeof duration_buf, "%s", "done");
    }
    snprintf(out, sizeof out, "completed %-9s %s", safe_name, duration_buf);
    return apa_dump_str(out);
}

/* ================================================================
 *  21. cc1317_get_tool_preview_max_len_json
 *      (display.py:get_tool_preview_max_len)
 * ================================================================ */

static int apa_tool_preview_max_len = 0;

/* PoP: cc1317_get_tool_preview_max_len_json @ agent/display.py:get_tool_preview_max_len */
/* fx = {"tool_preview_max_len": int?} -> configured max preview length. */
char *cc1317_get_tool_preview_max_len_json(const json_t *fx)
{

    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(fx, "tool_preview_max_len");
        if (v && v->type == JSON_NUMBER) apa_tool_preview_max_len = (int)v->num_val;
    }
    return apa_dump_int(apa_tool_preview_max_len);
}

/* ================================================================
 *  22. cc1318_set_friendly_tool_labels_json
 *      (display.py:set_friendly_tool_labels)
 * ================================================================ */

static bool apa_friendly_tool_labels = true;

/* PoP: cc1318_set_friendly_tool_labels_json @ agent/display.py:set_friendly_tool_labels */
/* fx = {"enabled": any} -> null (sets the global toggle). */
char *cc1318_set_friendly_tool_labels_json(const json_t *fx)
{
    const json_t *ev = apa_arg(fx, "enabled", "value", 0);

    apa_friendly_tool_labels = apa_truthy(ev) != 0;
    return apa_dump_null();
}

/* ================================================================
 *  23. cc1318_tool_verb_connector_json
 *      (display.py:tool_verb_connector)
 * ================================================================ */

/* PoP: cc1318_tool_verb_connector_json @ agent/display.py:tool_verb_connector */
/* fx = {"tool_name": str} -> " for " for search-like tools, else " ". */
char *cc1318_tool_verb_connector_json(const json_t *fx)
{
    const json_t *tv = apa_arg(fx, "tool_name", "value", 0);
    const char *tool_name = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
    const char *conn = " ";

    if (tool_name && (strcmp(tool_name, "web_search") == 0 ||
                      strcmp(tool_name, "search_files") == 0))
        conn = " for ";
    return apa_dump_str(conn);
}

/* ================================================================
 *  24. cc1316_split_unified_diff_sections_json
 *      (display.py:_split_unified_diff_sections)
 * ================================================================ */

static json_t *apa_split_lines(const char *s)
{
    json_t *lines = json_array();
    const char *p = s ? s : "";

    while (*p) {
        const char *start = p;
        while (*p && *p != '\n' && *p != '\r') p++;
        {
            size_t len = (size_t)(p - start);
            char *line = (char *)malloc(len + 1);
            if (line) {
                memcpy(line, start, len);
                line[len] = '\0';
                json_append(lines, json_string(line));
                free(line);
            }
        }
        if (*p == '\r' && p[1] == '\n') p += 2;
        else if (*p) p++;
    }
    return lines;
}

static char *apa_join_lines(const json_t *lines)
{
    apa_buf b;

    apa_binit(&b);
    if (lines && lines->type == JSON_ARRAY) {
        for (size_t i = 0; i < lines->c.count; i++) {
            const json_t *v = lines->c.items[i];
            if (i > 0) apa_bputc(&b, '\n');
            apa_bputs(&b, (v && v->type == JSON_STRING) ? v->str_val : "");
        }
    }
    return apa_btake(&b);
}

/* PoP: cc1316_split_unified_diff_sections_json @ agent/display.py:_split_unified_diff_sections */
/* fx = {"diff": str} or the diff itself -> array of per-file section strings. */
char *cc1316_split_unified_diff_sections_json(const json_t *fx)
{
    const json_t *dv = apa_arg(fx, "diff", "value", 0);
    const char *diff = (dv && dv->type == JSON_STRING) ? dv->str_val : "";
    json_t *lines = apa_split_lines(diff);
    json_t *sections = json_array();
    json_t *current = json_array();
    json_t *out = json_array();


    json_append(sections, current);
    for (size_t i = 0; i < lines->c.count; i++) {
        const json_t *ln = lines->c.items[i];
        const char *line = (ln && ln->type == JSON_STRING) ? ln->str_val : "";
        if (strncmp(line, "--- ", 4) == 0 && current->c.count > 0) {
            current = json_array();
            json_append(sections, current);
        }
        json_append(current, json_copy(ln));
    }
    for (size_t i = 0; i < sections->c.count; i++) {
        json_t *sec = sections->c.items[i];
        if (!sec || sec->type != JSON_ARRAY || sec->c.count == 0) continue;
        {
            char *joined = apa_join_lines(sec);
            json_append(out, json_string(joined));
            free(joined);
        }
    }
    json_free(lines);
    json_free(sections);
    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}

/* ================================================================
 *  25. is_available
 *      (monitoring/otlp_exporter.py:is_available)
 * ================================================================ */

/* PoP: is_available @ agent/monitoring/otlp_exporter.py:is_available */
/* fx = {} -> bool (no OTel SDK in the native build). */
char *is_available(const json_t *fx)
{
    (void)fx;
    return apa_dump_bool(false);
}

/* ================================================================
 *  26. _tokenize
 *      (learning_graph.py:_tokenize)
 * ================================================================ */

static int apa_tok_cmp(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* PoP: _tokenize @ agent/learning_graph.py:_tokenize */
/* fx = {"text": str} or the text itself -> sorted unique tokens (>= 3 chars). */
char *_tokenize(const json_t *fx)
{
    const json_t *tv = apa_arg(fx, "text", "value", 0);
    const char *text = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
    char *low = apa_lower_copy(text);
    char **toks = NULL;
    size_t ntok = 0, cap = 0;
    json_t *arr;
    const char *p;


    p = low ? low : "";
    while (*p) {
        if ((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) {
            const char *start = p;
            while ((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) p++;
            {
                size_t len = (size_t)(p - start);
                if (len >= 3) {
                    bool dup = false;
                    char *tok = (char *)malloc(len + 1);
                    if (!tok) continue;
                    memcpy(tok, start, len);
                    tok[len] = '\0';
                    for (size_t i = 0; i < ntok; i++)
                        if (strcmp(toks[i], tok) == 0) { dup = true; break; }
                    if (dup) { free(tok); continue; }
                    if (ntok == cap) {
                        size_t nc = cap ? cap * 2 : 16;
                        char **grown = (char **)realloc(toks, nc * sizeof *grown);
                        if (!grown) { free(tok); break; }
                        toks = grown;
                        cap = nc;
                    }
                    toks[ntok++] = tok;
                }
            }
        } else {
            p++;
        }
    }
    free(low);
    if (ntok > 1) qsort(toks, ntok, sizeof(char *), apa_tok_cmp);
    arr = json_array();
    for (size_t i = 0; i < ntok; i++) {
        json_append(arr, json_string(toks[i]));
        free(toks[i]);
    }
    free(toks);
    {
        char *dump = apa_dump(arr);
        json_free(arr);
        return dump;
    }
}

/* ================================================================
 *  27-30. learning_graph_render.py helpers
 * ================================================================ */

typedef struct {
    char   name[128];
    double count;
} apa_cat_count;

static int apa_cat_cmp(const void *a, const void *b)
{
    const apa_cat_count *x = (const apa_cat_count *)a;
    const apa_cat_count *y = (const apa_cat_count *)b;
    if (x->count < y->count) return 1;
    if (x->count > y->count) return -1;
    return strcmp(x->name, y->name);
}

static bool apa_node_is_memory(const json_t *node)
{
    if (!node || node->type != JSON_OBJECT) return false;
    return strcmp(json_get_str(node, "kind", ""), "memory") == 0;
}

static bool apa_node_ts(const json_t *node, double *out)
{
    const json_t *ts;
    if (!node || node->type != JSON_OBJECT) return false;
    ts = json_obj_get(node, "timestamp");
    if (!ts) return false;
    if (ts->type == JSON_NUMBER) { *out = ts->num_val; return true; }
    if (ts->type == JSON_STRING) {
        char *end = NULL;
        double d = strtod(ts->str_val ? ts->str_val : "", &end);
        if (end == ts->str_val) return false;
        *out = d;
        return true;
    }
    return false;
}

static char *apa_format_date(double ts)
{
    time_t t;
    struct tm *tmp;
    struct tm tm;
    char buf[32];

    if (!ts || !isfinite(ts)) return apa_dup("unknown");
    if (ts > 253402300799.0 || ts < -62167219200.0) return apa_dup("unknown");
    t = (time_t)ts;
    tmp = gmtime(&t);
    if (!tmp) return apa_dup("unknown");
    tm = *tmp;
    if (strftime(buf, sizeof buf, "%d %b %Y", &tm) == 0) return apa_dup("unknown");
    if (buf[0] == '0' && buf[1] != ' ') memmove(buf, buf + 1, strlen(buf) + 1);
    return apa_dup(buf);
}

static size_t apa_category_counts(const json_t *payload, apa_cat_count **out)
{
    apa_cat_count *cats = NULL;
    size_t n = 0, cap = 0;

    *out = NULL;
    if (!payload || payload->type != JSON_OBJECT) return 0;

    {
        const json_t *clusters = json_obj_get(payload, "clusters");
        if (clusters && clusters->type == JSON_ARRAY && clusters->c.count > 0) {
            for (size_t i = 0; i < clusters->c.count; i++) {
                const json_t *c = clusters->c.items[i];
                const json_t *catv;
                const char *cat;
                double cnt = 0;
                if (!c || c->type != JSON_OBJECT) continue;
                catv = json_obj_get(c, "category");
                cat = (catv && catv->type == JSON_STRING) ? catv->str_val : "";
                if (!cat[0] || strcmp(cat, "memory") == 0) continue;
                {
                    const json_t *cv = json_obj_get(c, "count");
                    if (cv && cv->type == JSON_NUMBER) cnt = cv->num_val;
                }
                if (n == cap) {
                    size_t nc = cap ? cap * 2 : 8;
                    apa_cat_count *grown = (apa_cat_count *)realloc(cats, nc * sizeof *grown);
                    if (!grown) break;
                    cats = grown;
                    cap = nc;
                }
                snprintf(cats[n].name, sizeof cats[n].name, "%s", cat);
                cats[n].count = cnt;
                n++;
            }
            *out = cats;
            return n;
        }
    }

    {
        const json_t *nodes = json_obj_get(payload, "nodes");
        if (nodes && nodes->type == JSON_ARRAY) {
            for (size_t i = 0; i < nodes->c.count; i++) {
                const json_t *nd = nodes->c.items[i];
                const char *cat;
                size_t k;
                bool found = false;
                if (!nd || nd->type != JSON_OBJECT) continue;
                if (apa_node_is_memory(nd)) continue;
                cat = json_get_str(nd, "category", "skill");
                if (!cat || !cat[0]) cat = "skill";
                for (k = 0; k < n; k++)
                    if (strcmp(cats[k].name, cat) == 0) {
                        cats[k].count += 1.0;
                        found = true;
                        break;
                    }
                if (!found) {
                    if (n == cap) {
                        size_t nc = cap ? cap * 2 : 8;
                        apa_cat_count *grown = (apa_cat_count *)realloc(cats, nc * sizeof *grown);
                        if (!grown) break;
                        cats = grown;
                        cap = nc;
                    }
                    snprintf(cats[n].name, sizeof cats[n].name, "%s", cat);
                    cats[n].count = 1.0;
                    n++;
                }
            }
            if (n > 1) qsort(cats, n, sizeof *cats, apa_cat_cmp);
        }
    }
    *out = cats;
    return n;
}

static void apa_hsl_to_rgb(double h, double s, double l, int *r, int *g, int *b)
{
    double hue = fmod(h, 360.0);
    double c, x, m, rr, gg, bb;

    if (hue < 0) hue += 360.0;
    c = (1.0 - fabs(2.0 * l - 1.0)) * s;
    x = c * (1.0 - fabs(fmod(hue / 60.0, 2.0) - 1.0));
    m = l - c / 2.0;
    if (hue < 60) { rr = c; gg = x; bb = 0; }
    else if (hue < 120) { rr = x; gg = c; bb = 0; }
    else if (hue < 180) { rr = 0; gg = c; bb = x; }
    else if (hue < 240) { rr = 0; gg = x; bb = c; }
    else if (hue < 300) { rr = x; gg = 0; bb = c; }
    else { rr = c; gg = 0; bb = x; }
    *r = (int)round((rr + m) * 255);
    *g = (int)round((gg + m) * 255);
    *b = (int)round((bb + m) * 255);
}

static char *apa_hsl_to_hex(double h, double s, double l)
{
    int r, g, b;
    char buf[8];

    apa_hsl_to_rgb(h, s, l, &r, &g, &b);
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    snprintf(buf, sizeof buf, "#%02X%02X%02X", r, g, b);
    return apa_dup(buf);
}

/* PoP: cc1983_axis_labels_json @ agent/learning_graph_render.py:axis_labels */
/* fx = {"payload": object} -> {"start": str, "end": str}. */
char *cc1983_axis_labels_json(const json_t *fx)
{
    const json_t *payload = apa_arg(fx, "payload", NULL, 0);
    const json_t *nodes = (payload && payload->type == JSON_OBJECT)
                              ? json_obj_get(payload, "nodes") : NULL;
    bool has_min = false, has_max = false;
    double min_ts = 0, max_ts = 0;
    json_t *out = json_object();


    if (nodes && nodes->type == JSON_ARRAY) {
        for (size_t i = 0; i < nodes->c.count; i++) {
            double ts;
            if (!apa_node_ts(nodes->c.items[i], &ts)) continue;
            if (!has_min || ts < min_ts) { min_ts = ts; has_min = true; }
            if (!has_max || ts > max_ts) { max_ts = ts; has_max = true; }
        }
    }
    if (has_min && has_max && max_ts > min_ts) {
        char *s = apa_format_date(min_ts);
        char *e = apa_format_date(max_ts);
        json_set(out, "start", json_string(s ? s : "unknown"));
        json_set(out, "end", json_string(e ? e : "unknown"));
        free(s);
        free(e);
    } else {
        json_set(out, "start", json_string("oldest"));
        json_set(out, "end", json_string("now"));
    }
    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}

/* PoP: cc1983_build_legend_json @ agent/learning_graph_render.py:build_legend */
/* fx = {"payload": object} -> [{glyph, style, label}, ...]. */
char *cc1983_build_legend_json(const json_t *fx)
{
    const json_t *payload = apa_arg(fx, "payload", NULL, 0);
    const json_t *nodes = (payload && payload->type == JSON_OBJECT)
                              ? json_obj_get(payload, "nodes") : NULL;
    size_t total = 0, memories = 0;
    json_t *out = json_array();
    json_t *s, *m;
    char label[64];


    if (nodes && nodes->type == JSON_ARRAY) {
        total = nodes->c.count;
        for (size_t i = 0; i < total; i++)
            if (apa_node_is_memory(nodes->c.items[i])) memories++;
    }
    s = json_object();
    json_set(s, "glyph", json_string("●"));
    json_set(s, "style", json_string("skill"));
    snprintf(label, sizeof label, "skills (%zu)", total - memories);
    json_set(s, "label", json_string(label));
    json_append(out, s);

    m = json_object();
    json_set(m, "glyph", json_string("◆"));
    json_set(m, "style", json_string("memory"));
    snprintf(label, sizeof label, "memories (%zu)", memories);
    json_set(m, "label", json_string(label));
    json_append(out, m);

    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}

/* PoP: cc1983_category_color_map_json @ agent/learning_graph_render.py:category_color_map */
/* fx = {"payload": object} -> {category: "#RRGGBB"}. */
char *cc1983_category_color_map_json(const json_t *fx)
{
    const json_t *payload = apa_arg(fx, "payload", NULL, 0);
    apa_cat_count *cats = NULL;
    size_t n = apa_category_counts(payload, &cats);
    json_t *out = json_object();


    for (size_t i = 0; i < n; i++) {
        double hue = fmod((double)i * 137.508, 360.0);
        char *hex = apa_hsl_to_hex(hue, 0.55, 0.62);
        json_set(out, cats[i].name, json_string(hex ? hex : ""));
        free(hex);
    }
    free(cats);
    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}

/* PoP: cc1983_category_legend_json @ agent/learning_graph_render.py:category_legend */
/* fx = {"payload": object, "limit": int?} -> [{glyph, color, label}, ...]. */
char *cc1983_category_legend_json(const json_t *fx)
{
    const json_t *payload = apa_arg(fx, "payload", NULL, 0);
    const json_t *lv = apa_arg(fx, "limit", NULL, 1);
    int limit = 4;
    apa_cat_count *cats = NULL;
    size_t n = apa_category_counts(payload, &cats);
    json_t *out = json_array();


    if (lv && lv->type == JSON_NUMBER) limit = (int)lv->num_val;
    if (limit < 0) limit = 0;

    {
        size_t shown = 0;
        for (size_t i = 0; i < n && shown < (size_t)limit; i++) {
            double hue = fmod((double)i * 137.508, 360.0);
            char *hex = apa_hsl_to_hex(hue, 0.55, 0.62);
            json_t *o = json_object();
            char label[160];
            json_set(o, "glyph", json_string("●"));
            json_set(o, "color", json_string(hex ? hex : ""));
            snprintf(label, sizeof label, "%s (%g)", cats[i].name, cats[i].count);
            json_set(o, "label", json_string(label));
            json_append(out, o);
            free(hex);
            shown++;
        }
        if (n > (size_t)limit) {
            json_t *o = json_object();
            char label[32];
            json_set(o, "glyph", json_string("·"));
            json_set(o, "color", json_string(""));
            snprintf(label, sizeof label, "+%zu", n - (size_t)limit);
            json_set(o, "label", json_string(label));
            json_append(out, o);
        }
    }
    free(cats);
    {
        char *dump = apa_dump(out);
        json_free(out);
        return dump;
    }
}
