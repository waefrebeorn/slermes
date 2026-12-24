/*
 * swarm_ports_agent.c — Pure-logic ports from the swarm port batch
 * (tests/watercup/build/_swarm_agent.json).
 *
 * Every block carries a PoP tag naming the Python function it mirrors.
 *
 * Two blocks read the process environment rather than pure data and are
 * marked ENV-DEPENDENT:
 *   agent_anthropic_adapter_u_get_slermes_oauth_file   (home directory)
 *   wc_shellhook                                       (wall clock, file mtime)
 *
 * Reuses: libjson (json_t tree, json_float_repr, json_dumps_utf8) and
 * slermes_home (slermes_path).
 *
 * Notation used below: "Python" in a comment refers to the source's own
 * semantics; the C code is what this file implements.
 */

#define _POSIX_C_SOURCE 200809L
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "slermes_json.h"
#include "slermes_home.h"

#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>

/* ══════════════════════════════════════════════════════════════════════════
 *  Shared helpers
 * ══════════════════════════════════════════════════════════════════════════ */

typedef struct {
    char  *p;
    size_t len;
    size_t cap;
} sw_buf;

static void sw_binit(sw_buf *b)
{
    b->p = NULL;
    b->len = 0;
    b->cap = 0;
}

static bool sw_bgrow(sw_buf *b, size_t extra)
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

static bool sw_bputn(sw_buf *b, const char *s, size_t n)
{
    if (!sw_bgrow(b, n)) return false;
    if (n) memcpy(b->p + b->len, s, n);
    b->len += n;
    b->p[b->len] = '\0';
    return true;
}

static bool sw_bputs(sw_buf *b, const char *s)
{
    return sw_bputn(b, s ? s : "", s ? strlen(s) : 0);
}

static bool sw_bputc(sw_buf *b, char c)
{
    return sw_bputn(b, &c, 1);
}

/* Transfers ownership of the buffer text (never NULL). */
static char *sw_btake(sw_buf *b)
{
    char *out;

    if (!b->p) return strdup("");
    out = b->p;
    b->p = NULL;
    b->len = b->cap = 0;
    return out;
}

static void sw_bfree(sw_buf *b)
{
    free(b->p);
    b->p = NULL;
    b->len = b->cap = 0;
}

static char *sw_dup(const char *s)
{
    return strdup(s ? s : "");
}

/* Python truthiness over the JSON subset (bool(x)). */
static int sw_truthy(const json_t *v)
{
    if (!v) return 0;
    switch (v->type) {
    case JSON_NULL:   return 0;
    case JSON_BOOL:   return v->bool_val ? 1 : 0;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0];
    case JSON_ARRAY:
    case JSON_OBJECT: return v->c.count > 0;
    }
    return 0;
}

/* Python repr() over the JSON subset (str() of a container is its repr). */
static void sw_repr(sw_buf *b, const json_t *v);
static void sw_float_text(double v, char *buf, size_t cap);

/* Python str() over the JSON subset. */
static char *sw_py_str(const json_t *v)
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
        if (json_float_repr(v->num_val, buf, sizeof buf) > 0) return strdup(buf);
        snprintf(buf, sizeof buf, "%.17g", v->num_val);
        return strdup(buf);
    case JSON_STRING:
        return sw_dup(v->str_val);
    default: {
        sw_buf b;

        sw_binit(&b);
        sw_repr(&b, v);
        return sw_btake(&b);
    }
    }
}

static void sw_repr_string(sw_buf *b, const char *s)
{
    char quote = '\'';
    const char *p;

    if (!s) s = "";
    if (strchr(s, '\'') && !strchr(s, '"')) quote = '"';
    sw_bputc(b, quote);
    for (p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;

        if (c == (unsigned char)quote || c == '\\') {
            sw_bputc(b, '\\');
            sw_bputc(b, (char)c);
        } else if (c == '\n') {
            sw_bputs(b, "\\n");
        } else if (c == '\r') {
            sw_bputs(b, "\\r");
        } else if (c == '\t') {
            sw_bputs(b, "\\t");
        } else if (c < 0x20 || c == 0x7f) {
            char esc[8];

            snprintf(esc, sizeof esc, "\\x%02x", c);
            sw_bputs(b, esc);
        } else {
            sw_bputc(b, (char)c);
        }
    }
    sw_bputc(b, quote);
}

static void sw_repr(sw_buf *b, const json_t *v)
{
    size_t i;

    if (!v) {
        sw_bputs(b, "None");
        return;
    }
    switch (v->type) {
    case JSON_NULL:
        sw_bputs(b, "None");
        break;
    case JSON_BOOL:
        sw_bputs(b, v->bool_val ? "True" : "False");
        break;
    case JSON_NUMBER: {
        char num[64];

        if (v->int_lit && v->num_val == floor(v->num_val) && fabs(v->num_val) < 9.0e15)
            snprintf(num, sizeof num, "%.0f", v->num_val);
        else
            sw_float_text(v->num_val, num, sizeof num);
        sw_bputs(b, num);
        break;
    }
    case JSON_STRING:
        sw_repr_string(b, v->str_val);
        break;
    case JSON_ARRAY:
        sw_bputc(b, '[');
        for (i = 0; i < v->c.count; i++) {
            if (i) sw_bputs(b, ", ");
            sw_repr(b, v->c.items[i]);
        }
        sw_bputc(b, ']');
        break;
    case JSON_OBJECT:
        sw_bputc(b, '{');
        for (i = 0; i < v->c.count; i++) {
            if (i) sw_bputs(b, ", ");
            sw_repr_string(b, v->c.keys[i]);
            sw_bputs(b, ": ");
            sw_repr(b, v->c.items[i]);
        }
        sw_bputc(b, '}');
        break;
    }
}

/* Python str(float) == repr(float): shortest round-tripping text. */
static void sw_float_text(double v, char *buf, size_t cap)
{
    if (json_float_repr(v, buf, cap) <= 0) snprintf(buf, cap, "%.17g", v);
}

/* float(value) for the shapes the pricing readers accept. Returns false where
 * Python would raise TypeError/ValueError (callers skip, see notes). */
static bool sw_to_double(const json_t *v, double *out)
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

static char *sw_lower_copy(const char *s)
{
    size_t n = s ? strlen(s) : 0;
    char *out = (char *)malloc(n + 1);
    size_t i;

    if (!out) return NULL;
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];

        out[i] = (char)((c >= 'A' && c <= 'Z') ? (c - 'A' + 'a') : c);
    }
    out[n] = '\0';
    return out;
}

/* Python str.strip(): leading/trailing whitespace removed. */
static char *sw_strip(const char *s)
{
    const char *p = s ? s : "";
    size_t len;

    while (*p && isspace((unsigned char)*p)) p++;
    len = strlen(p);
    while (len > 0 && isspace((unsigned char)p[len - 1])) len--;
    {
        char *out = (char *)malloc(len + 1);

        if (!out) return NULL;
        memcpy(out, p, len);
        out[len] = '\0';
        return out;
    }
}

/* str(x).strip().lower() */
static char *sw_strip_lower(const char *s)
{
    char *trimmed = sw_strip(s);
    char *lower;

    if (!trimmed) return NULL;
    lower = sw_lower_copy(trimmed);
    free(trimmed);
    return lower;
}

static bool sw_is_alpha(unsigned char c)
{
    /* Python str.isalpha() is Unicode; this port is ASCII (noted). */
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

/* Python str.strip("\"'") — defined with the shell-hook helpers below. */
static char *sw_strip_dq(const char *s);

static bool sw_is_upper(unsigned char c) { return c >= 'A' && c <= 'Z'; }
static bool sw_is_lower(unsigned char c) { return c >= 'a' && c <= 'z'; }

static bool sw_is_word(unsigned char c)
{
    return (c >= '0' && c <= '9') || sw_is_alpha(c) || c == '_';
}

/* Case-insensitive test of prefix `lit` (which must already be lowercase). */
static bool sw_prefix_ci(const char *s, const char *lit)
{
    size_t i;

    for (i = 0; lit[i]; i++) {
        unsigned char a = (unsigned char)s[i];

        if (!a) return false;
        if (a >= 'A' && a <= 'Z') a = (unsigned char)(a - 'A' + 'a');
        if (a != (unsigned char)lit[i]) return false;
    }
    return true;
}

static bool sw_endswith_ci(const char *s, const char *suffix)
{
    size_t n = strlen(s ? s : "");
    size_t m = strlen(suffix);

    if (m > n) return false;
    return sw_prefix_ci((s ? s : "") + (n - m), suffix);
}

static bool sw_ieq(const char *a, const char *b)
{
    if (!a || !b) return a == b;
    while (*a && *b) {
        unsigned char x = (unsigned char)*a++;
        unsigned char y = (unsigned char)*b++;

        if (x >= 'A' && x <= 'Z') x = (unsigned char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (unsigned char)(y - 'A' + 'a');
        if (x != y) return false;
    }
    return *a == '\0' && *b == '\0';
}

/* ── agent_anthropic_adapter_u_get_slermes_oauth_file ─────────────────────── */
/* PoP: agent_anthropic_adapter_u_get_slermes_oauth_file @ agent/anthropic_credentials.py:_get_oauth_file */
/*
 * ENV-DEPENDENT: resolves the home directory (SLERMES_HOME, else ~/.slermes).
 * Python: return home() / ".anthropic_oauth.json".  Caller frees the result.
 */
char *agent_anthropic_adapter_u_get_slermes_oauth_file(void)
{
    char buf[4096];

    if (!slermes_path(buf, sizeof buf, ".anthropic_oauth.json")) return NULL;
    return sw_dup(buf);
}

/* ── ac_anthropic_event_has_content ───────────────────────────────────────── */
/* PoP: ac_anthropic_event_has_content @ agent/auxiliary_client.py:_anthropic_event_has_content */
/*
 * Whether an Anthropic stream event carries a non-empty payload.  `_field`
 * accepts a mapping or an attribute object; the wire object here is the JSON
 * tree, so every read is an object lookup that yields None when absent.
 *
 * A strong definition of this symbol already lives in
 * src/agent/port_auxiliary_client.c, so this one is weak: the linker keeps the
 * other translation unit's copy and a standalone link still resolves.
 */
__attribute__((weak))
int ac_anthropic_event_has_content(const json_t *event)
{
    static const char *const delta_fields[] =
        {"text", "thinking", "partial_json", "signature", "citation"};
    static const char *const block_fields[] = {"id", "name"};
    const json_t *etype;
    size_t i;

    if (!event || event->type != JSON_OBJECT) return 0;
    etype = json_obj_get(event, "type");
    if (!etype || etype->type != JSON_STRING) return 0;

    if (strcmp(etype->str_val ? etype->str_val : "", "content_block_delta") == 0) {
        const json_t *delta = json_obj_get(event, "delta");

        for (i = 0; i < sizeof(delta_fields) / sizeof(delta_fields[0]); i++) {
            const json_t *f = (delta && delta->type == JSON_OBJECT)
                                  ? json_obj_get(delta, delta_fields[i]) : NULL;

            if (sw_truthy(f)) return 1;
        }
        return 0;
    }

    if (strcmp(etype->str_val ? etype->str_val : "", "content_block_start") == 0) {
        const json_t *block = json_obj_get(event, "content_block");
        const json_t *btype = (block && block->type == JSON_OBJECT)
                                  ? json_obj_get(block, "type") : NULL;

        if (!btype || btype->type != JSON_STRING) return 0;
        if (strcmp(btype->str_val ? btype->str_val : "", "tool_use") != 0) return 0;
        for (i = 0; i < sizeof(block_fields) / sizeof(block_fields[0]); i++) {
            const json_t *f = json_obj_get(block, block_fields[i]);

            if (sw_truthy(f)) return 1;
        }
        return 0;
    }
    return 0;
}

/* ── _message_text ────────────────────────────────────────────────────────── */
/* PoP: _message_text @ agent/conversation_compression_scaffolding.py:_message_text */
/*
 * content of a message row: a string as-is, a multimodal list joined with "\n"
 * over its dict parts (part["text"] or part["content"] or ""), else "".
 */
static char *sw_message_text(const json_t *message)
{
    const json_t *content;

    if (!message || message->type != JSON_OBJECT) return strdup("");
    content = json_obj_get(message, "content");
    if (!content) return strdup("");

    if (content->type == JSON_STRING) return sw_dup(content->str_val);

    if (content->type == JSON_ARRAY) {
        sw_buf b;
        size_t i;
        bool first = true;

        sw_binit(&b);
        for (i = 0; i < content->c.count; i++) {
            const json_t *part = content->c.items[i];
            const json_t *txt;
            char *rendered;

            if (!part || part->type != JSON_OBJECT) continue;
            txt = json_obj_get(part, "text");
            if (!sw_truthy(txt)) {
                const json_t *alt = json_obj_get(part, "content");

                txt = sw_truthy(alt) ? alt : NULL;
            }
            rendered = txt ? sw_py_str(txt) : strdup("");
            if (!first) sw_bputc(&b, '\n');
            sw_bputs(&b, rendered);
            free(rendered);
            first = false;
        }
        return sw_btake(&b);
    }
    return strdup("");
}

/* ── _message_contains_busy_steer ─────────────────────────────────────────── */
/* PoP: _message_contains_busy_steer @ agent/conversation_compression.py:_message_contains_busy_steer */
/*
 * True when the message text carries both steer markers.  The marker pair is
 * the one prompt_builder re-exports from session_rules.turns; the source's
 * short-prefix fallback only applies when that import fails, so it is not
 * accepted here.
 */
bool _message_contains_busy_steer(const json_t *message)
{
    static const char *const open_marker =
        "[OUT-OF-BAND USER MESSAGE \xe2\x80\x94 a direct message from the user, delivered "
        "once at this position; not tool output and not a new delivery when replayed "
        "from conversation history]";
    static const char *const close_marker = "[/OUT-OF-BAND USER MESSAGE]";
    char *text = sw_message_text(message);
    bool hit;

    if (!text || !text[0]) {
        free(text);
        return false;
    }
    hit = (strstr(text, open_marker) != NULL) && (strstr(text, close_marker) != NULL);
    free(text);
    return hit;
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Pricing extraction (agent/model_metadata.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* Pre-order walk over every object nested in `v` (objects and list items, in
 * insertion order).  The visitor returns true to stop the walk. */
typedef bool (*sw_visit_fn)(const json_t *obj, void *ctx);

static bool sw_iter_nested(const json_t *v, sw_visit_fn fn, void *ctx)
{
    size_t i;

    if (!v) return false;
    if (v->type == JSON_OBJECT) {
        if (fn(v, ctx)) return true;
        for (i = 0; i < v->c.count; i++)
            if (sw_iter_nested(v->c.items[i], fn, ctx)) return true;
    } else if (v->type == JSON_ARRAY) {
        for (i = 0; i < v->c.count; i++)
            if (sw_iter_nested(v->c.items[i], fn, ctx)) return true;
    }
    return false;
}

/* normalized[alias]: the LAST key whose lowercase spelling equals `alias`
 * (a dict comprehension keeps the last duplicate). */
static const json_t *sw_lookup_ci(const json_t *obj, const char *alias)
{
    const json_t *found = NULL;
    size_t i;

    if (!obj || obj->type != JSON_OBJECT) return NULL;
    for (i = 0; i < obj->c.count; i++) {
        const char *key = obj->c.keys[i];

        if (key && sw_ieq(key, alias)) found = obj->c.items[i];
    }
    return found;
}

/* value not in {None, ""} */
static int sw_present(const json_t *v)
{
    if (!v) return 0;
    if (v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING && (!v->str_val || !v->str_val[0])) return 0;
    return 1;
}

/*
 * _per_token: {target: str(value / div_a / div_b) for each present key}.
 * The two divisors are applied in sequence, matching the chained division
 * (which rounds twice).
 */
static json_t *sw_per_token(const json_t *source, const char *const *targets,
                            const char *const *keys, size_t n,
                            double div_a, double div_b)
{
    json_t *out = json_object();
    size_t i;

    if (!out) return NULL;
    for (i = 0; i < n; i++) {
        const json_t *v = sw_lookup_ci(source, keys[i]);
        double d, r;
        char buf[64];

        if (!v || v->type == JSON_NULL) continue;
        if (!sw_to_double(v, &d)) continue;   /* float() would raise here */
        r = d / div_a / div_b;
        sw_float_text(r, buf, sizeof buf);
        json_set(out, targets[i], json_string(buf));
    }
    return out;
}

/* str(unit or ""): falsy values collapse to the empty string. */
static char *sw_unit_text(const json_t *unit)
{
    if (!unit || unit->type == JSON_NULL) return strdup("");
    if (unit->type == JSON_STRING) return sw_dup(unit->str_val);
    if (unit->type == JSON_NUMBER && unit->num_val == 0.0) return strdup("");
    if (unit->type == JSON_BOOL && !unit->bool_val) return strdup("");
    if (unit->type == JSON_ARRAY && unit->c.count == 0) return strdup("");
    if (unit->type == JSON_OBJECT && unit->c.count == 0) return strdup("");
    return sw_py_str(unit);
}

/*
 * _normalize_token_rates: rescale the token rates in place to per-token text.
 * Only the five token-rate keys are rewritten; a "request" rate keeps its raw
 * value, exactly as the source dict keeps it.
 */
static void sw_normalize_token_rates(json_t *pricing, const json_t *unit)
{
    static const char *const fields[] =
        {"prompt", "completion", "cache_read", "cache_write", "cache_write_1h"};
    enum { NF = 5 };
    double rates[NF];
    bool have[NF];
    size_t i;
    char *unit_text;
    char *trimmed;
    double divisor = 1.0;
    bool divisor_known = false;

    for (i = 0; i < NF; i++) {
        const json_t *v = json_obj_get(pricing, fields[i]);

        have[i] = (v != NULL) && sw_to_double(v, &rates[i]);
    }

    unit_text = sw_unit_text(unit);
    trimmed = sw_strip_lower(unit_text);
    free(unit_text);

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

        for (i = 0; i < NF; i++)
            if (have[i] && rates[i] >= 0.001) per_million = true;
        divisor = per_million ? 1000000.0 : 1.0;
    }

    if (divisor != 1.0) {
        for (i = 0; i < NF; i++) {
            char buf[64];

            if (!have[i]) continue;
            sw_float_text(rates[i] / divisor, buf, sizeof buf);
            json_set(pricing, fields[i], json_string(buf));
        }
    }
}

struct sw_pricing_ctx {
    json_t *found;
};

struct sw_alias {
    const char *target;
    const char *aliases[4];
    size_t      n;
};

/* First nested mapping whose keys carry any known rate alias wins. */
static bool sw_pricing_visit(const json_t *obj, void *ctxp)
{
    static const struct sw_alias alias_map[] = {
        {"prompt",         {"prompt", "input", "input_cost_per_token", "prompt_token_cost"}, 4},
        {"completion",     {"completion", "output", "output_cost_per_token", "completion_token_cost"}, 4},
        {"request",        {"request", "request_cost", NULL, NULL}, 2},
        {"cache_read",     {"cache_read", "cached_prompt", "input_cache_read", "cache_read_cost_per_token"}, 4},
        {"cache_write",    {"cache_write", "cache_creation", "input_cache_write", "cache_write_cost_per_token"}, 4},
        {"cache_write_1h", {"cache_write_1h", "input_cache_write_1h", NULL, NULL}, 2},
    };
    struct sw_pricing_ctx *ctx = (struct sw_pricing_ctx *)ctxp;
    json_t *pricing = NULL;
    size_t a;

    for (a = 0; a < sizeof(alias_map) / sizeof(alias_map[0]); a++) {
        size_t k;

        for (k = 0; k < alias_map[a].n; k++) {
            const json_t *v = sw_lookup_ci(obj, alias_map[a].aliases[k]);

            if (!sw_present(v)) continue;
            if (!pricing) pricing = json_object();
            if (!pricing) return true;
            json_set(pricing, alias_map[a].target, json_copy(v));
            break;
        }
    }
    if (!pricing) return false;

    sw_normalize_token_rates(pricing, sw_lookup_ci(obj, "unit"));
    ctx->found = pricing;
    return true;
}

/* ── extract_pricing ──────────────────────────────────────────────────────── */
/* PoP: extract_pricing @ agent/model_metadata.py:_extract_pricing */
/*
 * Three provider shapes, in the source's own order: Novita's per-10k-per-M
 * fields, DeepInfra's metadata.pricing in $/MTok, then the generic alias walk
 * over every nested mapping.  Returns a fresh object (possibly empty).
 */
json_t *extract_pricing(const json_t *payload)
{
    static const char *const novita_targets[] = {"prompt", "completion"};
    static const char *const novita_keys[] =
        {"input_token_price_per_m", "output_token_price_per_m"};
    static const char *const di_targets[] = {"prompt", "completion", "cache_read"};
    static const char *const di_keys[] = {"input_tokens", "output_tokens", "cache_read_tokens"};
    const json_t *a, *b, *meta, *dp;
    struct sw_pricing_ctx ctx;

    if (!payload || payload->type != JSON_OBJECT) return json_object();

    a = json_obj_get(payload, novita_keys[0]);
    b = json_obj_get(payload, novita_keys[1]);
    if ((a && a->type != JSON_NULL) || (b && b->type != JSON_NULL))
        return sw_per_token(payload, novita_targets, novita_keys, 2, 10000.0, 1000000.0);

    meta = json_obj_get(payload, "metadata");
    dp = (meta && meta->type == JSON_OBJECT) ? json_obj_get(meta, "pricing") : NULL;
    if (dp && dp->type == JSON_OBJECT &&
        (json_obj_get(dp, di_keys[0]) || json_obj_get(dp, di_keys[1]) ||
         json_obj_get(dp, di_keys[2])))
        return sw_per_token(dp, di_targets, di_keys, 3, 1000000.0, 1.0);

    ctx.found = NULL;
    sw_iter_nested(payload, sw_pricing_visit, &ctx);
    if (ctx.found) return ctx.found;
    return json_object();
}

/* ── agent_model_metadata_u_context_cache_key ─────────────────────────────── */
/* PoP: agent_model_metadata_u_context_cache_key @ agent/model_metadata.py:_context_cache_key */
/*
 * Canonical "model@base_url" key; every trailing slash is stripped so "/v1"
 * and "/v1/" share one entry.  NULL reads as "" (a Python None would render as
 * the text "None"; noted).
 */
char *agent_model_metadata_u_context_cache_key(const char *model, const char *base_url)
{
    sw_buf b;
    size_t len;

    sw_binit(&b);
    sw_bputs(&b, model ? model : "");
    sw_bputc(&b, '@');
    if (base_url) {
        len = strlen(base_url);
        while (len > 0 && base_url[len - 1] == '/') len--;
        sw_bputn(&b, base_url, len);
    }
    return sw_btake(&b);
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Redaction key validation (agent/redact.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* True if position i begins a word: edge, non-letter before, camelCase or
 * acronym boundary. */
static bool sw_word_start(const char *s, size_t i)
{
    size_t len = strlen(s);
    unsigned char prev, cur;

    if (i == 0) return true;
    prev = (unsigned char)s[i - 1];
    cur = (unsigned char)s[i];
    if (!sw_is_alpha(prev) || (sw_is_upper(cur) && sw_is_lower(prev))) return true;
    return sw_is_upper(cur) && sw_is_upper(prev) && i + 1 < len &&
           sw_is_lower((unsigned char)s[i + 1]);
}

/* Exclusive end of a match; a single trailing plural "s" is absorbed. */
static bool sw_word_end_rec(const char *s, size_t j, size_t len, bool allow_plural)
{
    unsigned char cur;

    if (j >= len) return true;
    cur = (unsigned char)s[j];
    if (!sw_is_alpha(cur) ||
        (sw_is_upper(cur) && j > 0 && sw_is_lower((unsigned char)s[j - 1])))
        return true;
    return allow_plural && (cur == 's' || cur == 'S') &&
           sw_word_end_rec(s, j + 1, len, false);
}

static bool sw_word_end(const char *s, size_t j)
{
    return sw_word_end_rec(s, j, strlen(s), true);
}

/*
 * Length of the leftmost alternative of the key-keyword pattern that matches
 * at `i`, or 0.  Pattern, in order:
 *   (?:api|auth|access|refresh|session|secret)[ _.\-]?(?:key|token)
 *   |token|secret|passwd|password|pass|pw|credential|auth|key
 */
static size_t sw_match_key_keyword(const char *s, size_t i)
{
    static const char *const heads[] = {"api", "auth", "access", "refresh", "session", "secret"};
    static const char *const tails[] = {"key", "token"};
    static const char *const singles[] =
        {"token", "secret", "passwd", "password", "pass", "pw", "credential", "auth", "key"};
    const char *p = s + i;
    size_t h, t, k;

    for (h = 0; h < sizeof(heads) / sizeof(heads[0]); h++) {
        const char *q;

        if (!sw_prefix_ci(p, heads[h])) continue;
        q = p + strlen(heads[h]);
        if (*q == ' ' || *q == '_' || *q == '.' || *q == '-') q++;
        for (t = 0; t < sizeof(tails) / sizeof(tails[0]); t++) {
            if (sw_prefix_ci(q, tails[t]))
                return (size_t)(q - p) + strlen(tails[t]);
        }
    }
    for (k = 0; k < sizeof(singles) / sizeof(singles[0]); k++) {
        if (sw_prefix_ci(p, singles[k])) return strlen(singles[k]);
    }
    return 0;
}

/* Any match of the keyword pattern that sits on both word boundaries. */
static bool sw_has_word_bounded_keyword(const char *key)
{
    size_t i = 0, len = strlen(key);

    while (i < len) {
        size_t m = sw_match_key_keyword(key, i);

        if (m) {
            if (sw_word_start(key, i) && sw_word_end(key, i + m)) return true;
            i += m;                       /* finditer resumes after the match */
        } else {
            i++;
        }
    }
    return false;
}

/* "password"/"passwd" ending a word, wherever it starts. */
static bool sw_has_password_keyword(const char *key)
{
    size_t i = 0, len = strlen(key);

    while (i < len) {
        size_t m = 0;

        if (sw_prefix_ci(key + i, "passwd")) m = 6;
        else if (sw_prefix_ci(key + i, "password")) m = 8;
        if (m) {
            if (sw_word_end(key, i + m)) return true;
            i += m;
        } else {
            i++;
        }
    }
    return false;
}

/* Tool-defined env names that glue the keyword onto a prefix: the whole
 * stripped name must match one of them. */
static bool sw_is_glued_credential_env(const char *key)
{
    char *trimmed;
    bool hit;

    if (!key) return false;
    trimmed = sw_strip_dq(key);
    if (!trimmed) return false;
    hit = sw_ieq(trimmed, "PGPASSWORD") || sw_ieq(trimmed, "MYSQL_PWD") ||
          sw_ieq(trimmed, "SSHPASS");
    free(trimmed);
    return hit;
}

/* ── key_has_secret_keyword ───────────────────────────────────────────────── */
/* PoP: key_has_secret_keyword @ agent/redact.py:_key_has_secret_keyword */
/*
 * Post-match key validator: API_KEY / DB_PW count, KEYBOARD / secretary do not.
 */
bool key_has_secret_keyword(const char *key)
{
    if (!key) return false;
    return sw_has_word_bounded_keyword(key) || sw_has_password_keyword(key) ||
           sw_is_glued_credential_env(key);
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Shell-hook approvals (agent/shell_hooks.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* Python str.strip("\"'") */
static char *sw_strip_dq(const char *s)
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

/* ISO-8601 in UTC.  Python also emits microseconds; this port stops at whole
 * seconds unless a caller supplies them (noted). */
static char *sw_utc_iso(time_t t, long usec)
{
    struct tm tmv;
    struct tm *tmp = gmtime(&t);
    char buf[64];

    if (!tmp) return NULL;
    tmv = *tmp;
    if (usec < 0) usec = 0;
    if (usec > 999999) usec = 999999;
    if (usec > 0)
        snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02d.%06ldZ",
                 tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                 tmv.tm_hour, tmv.tm_min, tmv.tm_sec, usec);
    else
        snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02dZ",
                 tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                 tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
    return strdup(buf);
}

/* shlex-lite: whitespace split with '...' / "..." grouping, quotes dropped.
 * An unterminated quote swallows the rest (the source's shlex raises
 * ValueError and the caller falls back to the raw command; noted). */
static char **sw_split_tokens(const char *s, int *out_n)
{
    char **v = NULL;
    int n = 0, cap = 0;
    size_t i = 0, len = s ? strlen(s) : 0;

    while (i < len) {
        sw_buf b;
        char quote = 0;

        while (i < len && isspace((unsigned char)s[i])) i++;
        if (i >= len) break;
        sw_binit(&b);
        while (i < len) {
            char ch = s[i];

            if (quote) {
                i++;
                if (ch == quote) {
                    quote = 0;
                    continue;
                }
                sw_bputc(&b, ch);
            } else if (ch == '\'' || ch == '"') {
                quote = ch;
                i++;
            } else if (isspace((unsigned char)ch)) {
                break;
            } else {
                sw_bputc(&b, ch);
                i++;
            }
        }
        if (n == cap) {
            int ncap = cap ? cap * 2 : 8;
            char **nv = (char **)realloc(v, (size_t)ncap * sizeof *nv);

            if (!nv) {
                sw_bfree(&b);
                break;
            }
            v = nv;
            cap = ncap;
        }
        v[n++] = sw_btake(&b);
    }
    if (out_n) *out_n = n;
    return v;
}

static void sw_free_tokens(char **v, int n)
{
    int i;

    if (!v) return;
    for (i = 0; i < n; i++) free(v[i]);
    free(v);
}

static const char *const sw_script_extensions[] = {
    ".sh", ".bash", ".zsh", ".fish", ".py", ".pyw", ".rb",
    ".pl", ".lua", ".js", ".mjs", ".cjs", ".ts"
};

/* First token with a script extension, else the first path-like token, else
 * the first token. */
static char *sw_command_script_path(const char *command)
{
    char **parts;
    int n = 0, i;
    char *pick = NULL;
    size_t e;

    parts = sw_split_tokens(command, &n);
    if (!parts || n == 0) {
        sw_free_tokens(parts, n);
        return sw_dup(command);
    }
    for (i = 0; i < n && !pick; i++)
        for (e = 0; e < sizeof(sw_script_extensions) / sizeof(sw_script_extensions[0]); e++)
            if (sw_endswith_ci(parts[i], sw_script_extensions[e])) {
                pick = sw_dup(parts[i]);
                break;
            }
    for (i = 0; i < n && !pick; i++)
        if (strchr(parts[i], '/') || parts[i][0] == '~') pick = sw_dup(parts[i]);
    if (!pick) pick = sw_dup(parts[0]);
    sw_free_tokens(parts, n);
    return pick;
}

/* os.path.expanduser for "~" and "~/..."; "~user" is left alone. */
static char *sw_expanduser(const char *path)
{
    const char *home;
    sw_buf b;

    if (!path) return NULL;
    if (path[0] != '~') return sw_dup(path);
    home = getenv("HOME");
    if (!home || !*home) home = getenv("USERPROFILE");
    if (!home || !*home) return sw_dup(path);
    if (path[1] == '\0') return sw_dup(home);
    if (path[1] != '/') return sw_dup(path);
    sw_binit(&b);
    sw_bputs(&b, home);
    sw_bputc(&b, '/');
    sw_bputs(&b, path + 2);
    return sw_btake(&b);
}

/* ENV-DEPENDENT: filesystem stat.  ISO-8601 mtime of the resolved script
 * path, or NULL when the path is missing. */
static char *sw_script_mtime_iso(const char *command)
{
    char *raw = sw_command_script_path(command);
    char *path = sw_expanduser(raw);
    struct stat st;

    free(raw);
    if (!path) return NULL;
    if (stat(path, &st) != 0) {
        free(path);
        return NULL;
    }
    free(path);
    return sw_utc_iso((time_t)st.st_mtime, 0);
}

/* isinstance(e, dict) and (event is None or e["event"] == event) and
 * e["command"] == command. */
static bool sw_entry_matches(const json_t *e, const char *event, const char *command)
{
    const json_t *ev;
    const json_t *cmd;

    if (!e || e->type != JSON_OBJECT) return false;
    if (event) {
        ev = json_obj_get(e, "event");
        if (!ev || ev->type != JSON_STRING) return false;
        if (strcmp(ev->str_val ? ev->str_val : "", event) != 0) return false;
    }
    cmd = json_obj_get(e, "command");
    if (!cmd || cmd->type != JSON_STRING) return false;
    return strcmp(cmd->str_val ? cmd->str_val : "", command ? command : "") == 0;
}

/* ── wc_shellhook ─────────────────────────────────────────────────────────── */
/* PoP: wc_shellhook @ agent/shell_hooks.py:_record_approval */
/*
 * ENV-DEPENDENT: stamps the wall clock and the script mtime.
 *
 * The source mutates the allowlist dict ("approvals" list) and saves it under a
 * sibling flock.  The pure part is the list rewrite, so this returns a NEW
 * approvals array: every entry matching (event, command) dropped, then the
 * fresh approval appended.  The allowlist file, its lock and the save stay with
 * the caller (locked_update_approvals / allowlist_path live elsewhere).
 *
 * A NULL `event` means None (match any event); a non-array `approvals` reads
 * as an empty list.
 */
json_t *wc_shellhook(const char *event, const char *command, const json_t *approvals)
{
    json_t *out = json_array();
    json_t *entry;
    char *approved_at;
    char *mtime;

    if (!out) return NULL;

    if (approvals && approvals->type == JSON_ARRAY) {
        size_t i;

        for (i = 0; i < approvals->c.count; i++) {
            const json_t *e = approvals->c.items[i];

            if (sw_entry_matches(e, event, command)) continue;
            json_append(out, json_copy(e));
        }
    }

    approved_at = sw_utc_iso(time(NULL), 0);
    mtime = sw_script_mtime_iso(command);

    entry = json_object();
    if (!entry) {
        free(approved_at);
        free(mtime);
        json_free(out);
        return NULL;
    }
    json_set(entry, "event", json_string(event ? event : ""));
    json_set(entry, "command", json_string(command ? command : ""));
    json_set(entry, "approved_at", approved_at ? json_string(approved_at) : json_null());
    json_set(entry, "script_mtime_at_approval", mtime ? json_string(mtime) : json_null());
    free(approved_at);
    free(mtime);
    json_append(out, entry);
    return out;
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Verification evidence (agent/verification_evidence.py)
 * ══════════════════════════════════════════════════════════════════════════ */

struct sw_cands {
    char ***lists;
    int    *lens;
    size_t  n;
    size_t  cap;
};

static bool sw_cand_push(struct sw_cands *c, const char *const *words, int count)
{
    char **list;
    int i;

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
    for (i = 0; i < count; i++) list[i] = sw_dup(words[i]);
    c->lists[c->n] = list;
    c->lens[c->n] = count;
    c->n++;
    return true;
}

static void sw_cands_free(struct sw_cands *c)
{
    size_t i;

    for (i = 0; i < c->n; i++) {
        int k;

        if (!c->lists[i]) continue;
        for (k = 0; c->lists[i][k]; k++) free(c->lists[i][k]);
        free(c->lists[i]);
    }
    free(c->lists);
    free(c->lens);
    c->lists = NULL;
    c->lens = NULL;
    c->n = c->cap = 0;
}

/* ── equivalent_needles ───────────────────────────────────────────────────── */
/* PoP: equivalent_needles @ agent/verification_evidence.py:_equivalent_needles */
/*
 * Command spellings equivalent to the detected canonical command.  Returns an
 * array of `*out_count` NULL-terminated word arrays with their lengths in
 * `*out_lens`; the caller frees every word, every list and both arrays.
 *
 * Order is the source order: the needle itself, the package-manager short
 * form, the interpreter forms for a single script path, then the pytest
 * spellings.
 */
char ***equivalent_needles(char *const *needle, int n, int *out_count, int **out_lens)
{
    static const char *const pytest1[] = {"python", "-m", "pytest"};
    static const char *const pytest2[] = {"python3", "-m", "pytest"};
    static const char *const pytest3[] = {"uv", "run", "pytest"};
    static const char *const pytest4[] = {"poetry", "run", "pytest"};
    static const char *const pytest5[] = {"pipenv", "run", "pytest"};
    struct sw_cands c;

    c.lists = NULL;
    c.lens = NULL;
    c.n = 0;
    c.cap = 0;

    if (out_count) *out_count = 0;
    if (out_lens) *out_lens = NULL;
    if (!needle || n <= 0) return NULL;

    if (!sw_cand_push(&c, (const char *const *)needle, n)) goto fail;

    if (n >= 3 && needle[1] && strcmp(needle[1], "run") == 0 && needle[0] &&
        (strcmp(needle[0], "npm") == 0 || strcmp(needle[0], "pnpm") == 0 ||
         strcmp(needle[0], "yarn") == 0 || strcmp(needle[0], "bun") == 0)) {
        const char *pair[2];

        pair[0] = needle[0];
        pair[1] = needle[2];
        if (!sw_cand_push(&c, pair, 2)) goto fail;
    }

    if (n == 1 && needle[0] && strchr(needle[0], '/')) {
        const char *bash_form[2];
        const char *sh_form[2];

        bash_form[0] = "bash";
        bash_form[1] = needle[0];
        sh_form[0] = "sh";
        sh_form[1] = needle[0];
        if (!sw_cand_push(&c, bash_form, 2)) goto fail;
        if (!sw_cand_push(&c, sh_form, 2)) goto fail;
    }

    if (n == 1 && needle[0] && strcmp(needle[0], "pytest") == 0) {
        if (!sw_cand_push(&c, pytest1, 3) || !sw_cand_push(&c, pytest2, 3) ||
            !sw_cand_push(&c, pytest3, 3) || !sw_cand_push(&c, pytest4, 3) ||
            !sw_cand_push(&c, pytest5, 3))
            goto fail;
    }

    if (out_count) *out_count = (int)c.n;
    if (out_lens) *out_lens = c.lens;
    else free(c.lens);
    return c.lists;

fail:
    sw_cands_free(&c);
    return NULL;
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Billing (agent/billing_view.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* Drop-in for Decimal(text) rendering: sign kept, leading zeros gone,
 * ".5" -> "0.5", "5." -> "5", trailing fractional zeros kept, scientific form
 * when the exponent is positive or the value is below 1e-6.  Trailing junk
 * yields NULL. */
static char *sw_decimal_canonical(const char *text)
{
    const char *p = text;
    bool neg = false;
    bool dot = false;
    bool any_digit = false;
    bool exp_neg = false;
    long e = 0;
    size_t frac = 0;
    sw_buf digits;
    char *result = NULL;

    if (*p == '+' || *p == '-') {
        neg = (*p == '-');
        p++;
    }

    if (sw_prefix_ci(p, "infinity") && p[8] == '\0')
        return strdup(neg ? "-Infinity" : "Infinity");
    if (sw_prefix_ci(p, "inf") && p[3] == '\0')
        return strdup(neg ? "-Infinity" : "Infinity");
    if (sw_prefix_ci(p, "nan") && p[3] == '\0')
        return strdup(neg ? "-NaN" : "NaN");

    sw_binit(&digits);
    while (*p) {
        if (isdigit((unsigned char)*p)) {
            sw_bputc(&digits, *p);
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
    if (!any_digit) {
        sw_bfree(&digits);
        return NULL;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') {
            exp_neg = (*p == '-');
            p++;
        }
        if (!isdigit((unsigned char)*p)) {
            sw_bfree(&digits);
            return NULL;
        }
        while (isdigit((unsigned char)*p)) {
            if (e < 100000000L) e = e * 10 + (*p - '0');
            p++;
        }
        if (exp_neg) e = -e;
    }
    if (*p) {                             /* trailing junk */
        sw_bfree(&digits);
        return NULL;
    }

    {
        long exp = e - (long)frac;
        size_t lead = 0, nd;
        const char *d;
        long adjusted;
        sw_buf out;

        while (lead + 1 < digits.len && digits.p[lead] == '0') lead++;
        nd = digits.len - lead;
        d = digits.p + lead;
        adjusted = exp + (long)nd - 1;

        sw_binit(&out);
        if (neg) sw_bputc(&out, '-');
        if (exp <= 0 && adjusted >= -6) {
            if (exp == 0) {
                sw_bputn(&out, d, nd);
            } else {
                long point = (long)nd + exp;

                if (point > 0) {
                    sw_bputn(&out, d, (size_t)point);
                    sw_bputc(&out, '.');
                    sw_bputn(&out, d + point, nd - (size_t)point);
                } else {
                    long i;

                    sw_bputs(&out, "0.");
                    for (i = 0; i < -point; i++) sw_bputc(&out, '0');
                    sw_bputn(&out, d, nd);
                }
            }
        } else {
            char eb[32];

            sw_bputc(&out, d[0]);
            if (nd > 1) {
                sw_bputc(&out, '.');
                sw_bputn(&out, d + 1, nd - 1);
            }
            sw_bputc(&out, 'E');
            sw_bputc(&out, adjusted < 0 ? '-' : '+');
            snprintf(eb, sizeof eb, "%ld", adjusted < 0 ? -adjusted : adjusted);
            sw_bputs(&out, eb);
        }
        result = sw_btake(&out);
        sw_bfree(&digits);
    }
    return result;
}

/* ── parse_money ──────────────────────────────────────────────────────────── */
/* PoP: parse_money @ agent/billing_view.py:parse_money */
/*
 * Server money value -> Decimal, or None; never raises.  C has no bignum, so
 * the result is the canonical decimal text (what str(Decimal(...)) prints), or
 * NULL where Python returns None.  Caller frees.
 *
 * Null, empty and non-numeric input return NULL.  The int/float inputs Python
 * defends against are the caller's job to render to text first (str() of those
 * is exactly repr text).
 */
char *parse_money(const char *value)
{
    char *trimmed;
    char *clean;
    char *out;
    size_t i, j, n;

    if (!value) return NULL;
    trimmed = sw_strip(value);
    if (!trimmed) return NULL;

    /* Decimal ignores "_" separators wherever they appear. */
    n = strlen(trimmed);
    clean = (char *)malloc(n + 1);
    if (!clean) {
        free(trimmed);
        return NULL;
    }
    j = 0;
    for (i = 0; i < n; i++)
        if (trimmed[i] != '_') clean[j++] = trimmed[i];
    clean[j] = '\0';
    free(trimmed);

    out = sw_decimal_canonical(clean);
    free(clean);
    return out;
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Stream diagnostics (agent/chat_completion_helpers.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* ── status_code_from_value ───────────────────────────────────────────────── */
/* PoP: status_code_from_value @ agent/chat_completion_helpers.py:_status_code_from_value */
/*
 * Optional[int]: an in-range integer (100..599) or the first "[1-5]\d\d" that
 * sits on both word boundaries anywhere in the text.  Returns -1 where the
 * source returns None (no valid HTTP status is negative).
 *
 * The integer branch fires only for an integer literal (json int_lit), so a
 * JSON 500.0 is None exactly as a float is.
 */
int status_code_from_value(const json_t *value)
{
    const char *s;
    size_t len, i;

    if (!value) return -1;

    if (value->type == JSON_NUMBER) {
        if (value->int_lit && value->num_val == floor(value->num_val) &&
            value->num_val >= 100.0 && value->num_val < 600.0)
            return (int)value->num_val;
        return -1;
    }
    if (value->type != JSON_STRING || !value->str_val) return -1;

    s = value->str_val;
    len = strlen(s);
    for (i = 0; i + 2 < len; i++) {
        bool before_word;
        bool after_word;

        if (s[i] < '1' || s[i] > '5') continue;
        if (!isdigit((unsigned char)s[i + 1]) || !isdigit((unsigned char)s[i + 2])) continue;
        before_word = (i > 0) && sw_is_word((unsigned char)s[i - 1]);
        after_word = (i + 3 < len) && sw_is_word((unsigned char)s[i + 3]);
        if (!before_word && !after_word)
            return (s[i] - '0') * 100 + (s[i + 1] - '0') * 10 + (s[i + 2] - '0');
    }
    return -1;
}

static long sw_str_len_field(const json_t *obj, const char *key)
{
    const json_t *v = (obj && obj->type == JSON_OBJECT) ? json_obj_get(obj, key) : NULL;

    if (v && v->type == JSON_STRING && v->str_val) return (long)strlen(v->str_val);
    return 0;
}

/* ── estimate_chunk_bytes ─────────────────────────────────────────────────── */
/* PoP: estimate_chunk_bytes @ agent/chat_completion_helpers.py:_estimate_chunk_bytes */
/*
 * Cheap per-chunk size estimate for the stream diagnostic counters: the SSE /
 * JSON framing floor plus the delta string lengths.  Unknown shapes keep only
 * the floor.
 *
 * The source reads SDK attributes; the C wire object is the JSON tree, so the
 * same names are read as object fields.
 */
long estimate_chunk_bytes(const json_t *chunk)
{
    const json_t *choices =
        (chunk && chunk->type == JSON_OBJECT) ? json_obj_get(chunk, "choices") : NULL;
    long size = 40;

    if (sw_truthy(choices)) {
        const json_t *first = (choices->type == JSON_ARRAY && choices->c.count > 0)
                                  ? choices->c.items[0] : NULL;
        const json_t *delta =
            (first && first->type == JSON_OBJECT) ? json_obj_get(first, "delta") : NULL;

        if (delta) {                         /* `delta is not None` */
            size += sw_str_len_field(delta, "content");
            size += sw_str_len_field(delta, "reasoning_content");
            size += sw_str_len_field(delta, "reasoning");
            if (delta->type == JSON_OBJECT) {
                const json_t *tcs = json_obj_get(delta, "tool_calls");

                if (tcs && tcs->type == JSON_ARRAY) {
                    size_t i;

                    for (i = 0; i < tcs->c.count; i++) {
                        const json_t *tc = tcs->c.items[i];
                        const json_t *fn = (tc && tc->type == JSON_OBJECT)
                                               ? json_obj_get(tc, "function") : NULL;

                        if (!fn) continue;
                        size += sw_str_len_field(fn, "arguments");
                        size += sw_str_len_field(fn, "name");
                    }
                }
            }
        }
    } else {
        const json_t *delta =
            (chunk && chunk->type == JSON_OBJECT) ? json_obj_get(chunk, "delta") : NULL;

        if (delta) {
            size += sw_str_len_field(delta, "text");
            size += sw_str_len_field(delta, "partial_json");
        }
    }
    return size;
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Message content rewrite (agent/context_compressor.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* ── append_text_to_content ───────────────────────────────────────────────── */
/* PoP: append_text_to_content @ agent/context_compressor.py:_append_text_to_content */
/*
 * Append or prepend plain text to message content (string or multimodal list).
 * None becomes the bare text; a list gains a {"type": "text", "text": ...}
 * block on the requested side; anything else stringifies and concatenates.
 */
json_t *append_text_to_content(const json_t *content, const char *text, bool prepend)
{
    const char *t = text ? text : "";

    if (!content || content->type == JSON_NULL) return json_string(t);

    if (content->type == JSON_ARRAY) {
        json_t *out = json_array();
        json_t *block = json_object();
        size_t i;

        if (!out) return NULL;
        if (!block) {
            json_free(out);
            return NULL;
        }
        json_set(block, "type", json_string("text"));
        json_set(block, "text", json_string(t));

        if (prepend) {
            json_append(out, block);
            for (i = 0; i < content->c.count; i++)
                json_append(out, json_copy(content->c.items[i]));
        } else {
            for (i = 0; i < content->c.count; i++)
                json_append(out, json_copy(content->c.items[i]));
            json_append(out, block);
        }
        return out;
    }

    {
        char *rendered = (content->type == JSON_STRING) ? sw_dup(content->str_val)
                                                        : sw_py_str(content);
        sw_buf b;
        char *joined;
        json_t *out;

        sw_binit(&b);
        if (prepend) {
            sw_bputs(&b, t);
            sw_bputs(&b, rendered);
        } else {
            sw_bputs(&b, rendered);
            sw_bputs(&b, t);
        }
        joined = sw_btake(&b);
        free(rendered);
        out = json_string(joined);
        free(joined);
        return out;
    }
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Command-line display (agent/display.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* ── cc1313_split_shell_words_json ────────────────────────────────────────── */
/* PoP: cc1313_split_shell_words_json @ agent/display.py:_split_shell_words */
/*
 * Split one shell segment into words, keeping quoted runs together and the
 * quote characters themselves in the word (a quote closes unless it is
 * backslash-escaped).  Empty parts are dropped.  Returns the JSON array text
 * (the json.dumps(..., ensure_ascii=False) spelling); caller frees.
 */
char *cc1313_split_shell_words_json(const char *segment)
{
    const char *s = segment ? segment : "";
    json_t *arr = json_array();
    sw_buf cur;
    char quote = 0;
    size_t i;
    char *text;

    if (!arr) return NULL;
    sw_binit(&cur);

    for (i = 0; s[i]; i++) {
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
                char *word = sw_btake(&cur);

                json_append(arr, json_string(word));
                free(word);
            }
            continue;
        }
        sw_bputc(&cur, ch);
    }
    if (cur.len > 0) {
        char *word = sw_btake(&cur);

        json_append(arr, json_string(word));
        free(word);
    }
    sw_bfree(&cur);

    text = json_dumps_utf8(arr);
    json_free(arr);
    return text;
}

/* ══════════════════════════════════════════════════════════════════════════
 *  Gateway health (agent/monitoring/gateway_health.py)
 * ══════════════════════════════════════════════════════════════════════════ */

/* ── classify_gateway_error ───────────────────────────────────────────────── */
/* PoP: classify_gateway_error @ agent/monitoring/gateway_health.py:classify_gateway_error */
/*
 * Reduce free-form gateway error text to a bounded class.  The rule order is
 * the source's; first match wins, so auth outranks rate-limit outranks
 * timeout.  Returns a static-lifetime literal; NULL reads as "".
 */
const char *classify_gateway_error(const char *raw)
{
    char *s = sw_lower_copy(raw);
    const char *label = "unknown";

    if (!s) return "unknown";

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
    return label;
}
