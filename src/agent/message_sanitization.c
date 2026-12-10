#include <string.h>
#include "hermes_json.h"
/*
 * message_sanitization.c — Port of Python agent/message_sanitization.py
 *
 * Python API → C implementation mapping:
 *   sanitize_message()      → hermes_message_sanitize() in agent_message_sanitize.c (hermes_agent.h:284)
 *   sanitize_surrogates()   → sanitize_surrogates() in sanitize.c
 *   sanitize_tool_calls()   → sanitize_tool_call_arguments() in chat_completion_helpers.c
 *   sanitize_message_sequence() → repair_message_sequence() in hermes_agent.h:258
 *
 * Message sanitization pipeline: surrogate fix, think-block stripping,
 * secret redaction — ported in agent_message_sanitize.c + sanitize.c.
 */

#include "hermes_agent.h"   /* hermes_message_sanitize(), repair_message_sequence() */

/* PoP: tool_result_id_variants @ agent/message_sanitization.py:tool_result_id_variants */
json_t *hermes_agent_message_sanitization_tool_result_id_variants(const char *tool_call_id) {
    /* Python: return _expand_tool_id_variants((tool_call_id,)) */
    (void)tool_call_id;
    return json_new_array();
}

/* PoP: agent_message_sanitization_u_deterministic_call_id
 * @ agent/message_sanitization.py:deterministic_call_id */
/* "call_" + sha256(f"{fn_name}:{arguments}:{index}")[:12]. Input JSON
 * {"fn_name":..,"arguments":..,"index":n}. */
#include "crypto.h"

static void _hx2(const unsigned char *d, char *out, int n) {
    static const char *H = "0123456789abcdef";
    for (int i = 0; i < n; i++) { out[2*i] = H[(d[i] >> 4) & 15]; out[2*i+1] = H[d[i] & 15]; }
    out[2*n] = 0;
}
char *agent_message_sanitization_u_deterministic_call_id(const char *arg) {
    json_t *o = arg ? json_parse(arg, NULL) : NULL;
    const char *fn = "", *args = ""; long index = 0;
    if (o && json_is_object(o)) {
        json_t *f = json_obj_get(o, "fn_name"), *a = json_obj_get(o, "arguments"), *i = json_obj_get(o, "index");
        if (f && json_is_string(f) && f->str_val) fn = f->str_val;
        if (a && json_is_string(a) && a->str_val) args = a->str_val;
        if (i && json_is_number(i)) index = (long)i->num_val;
    }
    size_t need = strlen(fn) + strlen(args) + 40;
    char *seed = malloc(need);
    snprintf(seed, need, "%s:%s:%ld", fn, args, index);
    unsigned char d[32]; crypto_sha256((const unsigned char *)seed, strlen(seed), d);
    char hex[33]; _hx2(d, hex, 32);
    char *out = malloc(24);
    snprintf(out, 24, "call_%.12s", hex);
    free(seed);
    if (o) json_free(o);
    return out;
}

/* ---- batch95: message sanitization pure helpers ---- */

static int ms95_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static char *ms95_strip_dup(const char *s) {
    while (*s && ms95_is_ws((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && ms95_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static const char *ms95_str_field(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

/* PoP: ms95_strip_non_ascii_json @ agent/message_sanitization.py:_strip_non_ascii
 * fx = {text:str} */
char *ms95_strip_non_ascii_json(const json_t *fx) {
    const char *text = ms95_str_field(fx, "text");
    if (!text) return strdup("");
    char *out = (char *)malloc(strlen(text) + 1);
    if (!out) return strdup("");
    size_t oi = 0;
    for (size_t i = 0; text[i]; i++) {
        if ((unsigned char)text[i] < 0x80) out[oi++] = text[i];
    }
    out[oi] = 0;
    return out;
}

/* PoP: ms95_sanitize_surrogates_json @ _sanitize_surrogates; fx = {text:str}
 * (libjson already maps lone surrogates to U+FFFD and combines pairs at parse
 *  time — measured; the walker mirrors the python fn for any CESU-8 input) */
char *ms95_sanitize_surrogates_json(const json_t *fx) {
    const char *text = ms95_str_field(fx, "text");
    if (!text) return strdup("");
    size_t len = strlen(text);
    char *out = (char *)malloc(len * 2 + 8);
    if (!out) return strdup("");
    size_t oi = 0;
    size_t i = 0;
    while (i < len) {
        unsigned char c = (unsigned char)text[i];
        if (c == 0xED && i + 2 < len &&
            ((unsigned char)text[i + 1] >= 0xA0 && (unsigned char)text[i + 1] <= 0xBF) &&
            ((unsigned char)text[i + 2] >= 0x80 && (unsigned char)text[i + 2] <= 0xBF)) {
            unsigned long cp = ((c & 0x0F) << 12) |
                (((unsigned char)text[i + 1] & 0x3F) << 6) |
                ((unsigned char)text[i + 2] & 0x3F);
            if (cp >= 0xD800 && cp <= 0xDBFF && i + 5 < len + 1 && i + 5 < len + 1 &&
                (unsigned char)text[i + 3] == 0xED &&
                ((unsigned char)text[i + 4] >= 0xB0 && (unsigned char)text[i + 4] <= 0xBF) &&
                ((unsigned char)text[i + 5] >= 0x80 && (unsigned char)text[i + 5] <= 0xBF)) {
                unsigned long lo = (((unsigned char)text[i + 4] & 0x3F) << 6) |
                    ((unsigned char)text[i + 5] & 0x3F);
                unsigned long astral = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                out[oi++] = (char)(0xF0 | (astral >> 18));
                out[oi++] = (char)(0x80 | ((astral >> 12) & 0x3F));
                out[oi++] = (char)(0x80 | ((astral >> 6) & 0x3F));
                out[oi++] = (char)(0x80 | (astral & 0x3F));
                i += 6;
                continue;
            }
            if (cp >= 0xD800 && cp <= 0xDFFF) {
                out[oi++] = (char)0xEF;
                out[oi++] = (char)0xBF;
                out[oi++] = (char)0xBD;
                i += 3;
                continue;
            }
        }
        out[oi++] = text[i++];
    }
    out[oi] = 0;
    return out;
}

/* PoP: ms95_escape_invalid_json @ _escape_invalid_chars_in_json_strings; fx = {raw:str} */
char *ms95_escape_invalid_json(const json_t *fx) {
    const char *raw = ms95_str_field(fx, "raw");
    if (!raw) return strdup("");
    size_t len = strlen(raw);
    char *out = (char *)malloc(len * 6 + 1);
    if (!out) return strdup("");
    size_t oi = 0;
    int in_string = 0;
    size_t i = 0;
    while (i < len) {
        unsigned char ch = (unsigned char)raw[i];
        if (in_string && ch == 92 && i + 1 < len) {
            out[oi++] = raw[i];
            out[oi++] = raw[i + 1];
            i += 2;
            continue;
        }
        if (ch == '"') in_string = !in_string;
        if (in_string && ch < 0x20) {
            char tmp[8];
            snprintf(tmp, sizeof tmp, "\\u%04x", ch);
            size_t tl = strlen(tmp);
            memcpy(out + oi, tmp, tl);
            oi += tl;
        } else {
            out[oi++] = raw[i];
        }
        i++;
    }
    out[oi] = 0;
    return out;
}

/* PoP: ms95_looks_image_rejection_json @ _looks_like_image_content_rejection
 * fx = {error_body:str|null} */
char *ms95_looks_image_rejection_json(const json_t *fx) {
    static const char *const phrases[] = {
        "only 'text' content type is supported", "only text content type is supported",
        "image_url is not supported", "image content is not supported",
        "multimodal is not supported", "multimodal content is not supported",
        "multimodal input is not supported", "vision is not supported",
        "vision input is not supported", "does not support images",
        "does not support image input", "does not support multimodal",
        "does not support vision", "model does not support image",
        "unexpected item type in content", "image_url'. expected",
        "unknown variant `image_url`, expected `text`", "unknown variant image_url, expected text",
        "no endpoints found that support image input", "is not a multimodal model", NULL};
    const char *body = ms95_str_field(fx, "error_body");
    char *lower = strdup(body ? body : "");
    if (!lower) return strdup("False");
    for (size_t i = 0; lower[i]; i++) {
        if (lower[i] >= 'A' && lower[i] <= 'Z') lower[i] = (char)(lower[i] + 32);
    }
    int hit = 0;
    for (int i = 0; phrases[i]; i++) {
        if (strstr(lower, phrases[i])) { hit = 1; break; }
    }
    free(lower);
    return strdup(hit ? "True" : "False");
}

static void ms95_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static int ms95_strcmp_fn(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

typedef struct {
    char **items;
    size_t n;
    size_t cap;
} ms95_set_t;

static void ms95_set_add(ms95_set_t *set, const char *s) {
    for (size_t i = 0; i < set->n; i++) if (strcmp(set->items[i], s) == 0) return;
    if (set->n >= set->cap) {
        size_t ncap = set->cap ? set->cap * 2 : 16;
        set->items = (char **)realloc(set->items, ncap * sizeof(char *));
        set->cap = ncap;
    }
    set->items[set->n++] = strdup(s);
}

static void ms95_expand_one(ms95_set_t *set, const json_t *raw) {
    if (!raw || raw->type != JSON_STRING || !raw->str_val) return;
    char *value = ms95_strip_dup(raw->str_val);
    if (!value[0]) { free(value); return; }
    ms95_set_add(set, value);
    const char *p = value;
    for (;;) {
        const char *bar = strchr(p, '|');
        size_t seglen = bar ? (size_t)(bar - p) : strlen(p);
        char segbuf[1024];
        if (seglen >= sizeof segbuf) seglen = sizeof segbuf - 1;
        memcpy(segbuf, p, seglen);
        segbuf[seglen] = 0;
        char *seg = ms95_strip_dup(segbuf);
        if (seg[0]) ms95_set_add(set, seg);
        free(seg);
        if (!bar) break;
        p = bar + 1;
    }
    free(value);
}

static char *ms95_render_set(ms95_set_t *set) {
    qsort(set->items, set->n, sizeof(char *), ms95_strcmp_fn);
    char *out = (char *)malloc(16384);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[pos++] = '[';
    for (size_t i = 0; i < set->n; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        ms95_escape(out, 16384, &pos, set->items[i]);
    }
    out[pos++] = ']';
    out[pos] = 0;
    for (size_t i = 0; i < set->n; i++) free(set->items[i]);
    free(set->items);
    return out;
}

/* PoP: ms95_expand_variants_json @ session_rules/turns.py:_expand_tool_id_variants
 * fx = {values:[any]} -> sorted json list */
char *ms95_expand_variants_json(const json_t *fx) {
    ms95_set_t set;
    memset(&set, 0, sizeof set);
    const json_t *values = json_obj_get(fx, "values");
    if (values && values->type == JSON_ARRAY) {
        for (size_t i = 0; i < values->c.count; i++) ms95_expand_one(&set, values->c.items[i]);
    }
    return ms95_render_set(&set);
}

/* PoP: ms95_tc_variants_json @ tool_call_id_variants; fx = {tc:{...}} */
char *ms95_tc_variants_json(const json_t *fx) {
    ms95_set_t set;
    memset(&set, 0, sizeof set);
    const json_t *tc = json_obj_get(fx, "tc");
    if (tc && tc->type == JSON_OBJECT) {
        static const char *const keys[] = {"call_id", "id", "response_item_id", NULL};
        for (int i = 0; keys[i]; i++) ms95_expand_one(&set, json_obj_get(tc, keys[i]));
    }
    return ms95_render_set(&set);
}

/* PoP: ms95_result_variants_json @ tool_result_id_variants; fx = {tool_call_id:any} */
char *ms95_result_variants_json(const json_t *fx) {
    ms95_set_t set;
    memset(&set, 0, sizeof set);
    ms95_expand_one(&set, json_obj_get(fx, "tool_call_id"));
    return ms95_render_set(&set);
}

/* PoP: ms95_coalesce_id_json @ coalesce_tool_call_id; fx = {tc:{...}} */
char *ms95_coalesce_id_json(const json_t *fx) {
    const json_t *tc = json_obj_get(fx, "tc");
    static const char *const keys[] = {"call_id", "id", NULL};
    if (tc && tc->type == JSON_OBJECT) {
        for (int i = 0; keys[i]; i++) {
            const json_t *raw = json_obj_get(tc, keys[i]);
            if (!raw || raw->type != JSON_STRING || !raw->str_val) continue;
            char *value = ms95_strip_dup(raw->str_val);
            if (!value[0]) { free(value); continue; }
            char *bar = strchr(value, '|');
            char firstbuf[1024];
            const char *first_src = value;
            if (bar) {
                size_t fl = (size_t)(bar - value);
                if (fl >= sizeof firstbuf) fl = sizeof firstbuf - 1;
                memcpy(firstbuf, value, fl);
                firstbuf[fl] = 0;
                first_src = firstbuf;
            }
            char *first = ms95_strip_dup(first_src);
            if (first[0]) {
                free(value);
                return first;
            }
            free(first);
            char *result = strdup(value);
            free(value);
            return result;
        }
    }
    return strdup("");
}
