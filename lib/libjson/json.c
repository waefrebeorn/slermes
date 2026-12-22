/*
 * json.c — Standalone JSON parser/serializer.
 * Recursive-descent, zero external deps. Never calls exit().
 *
 * MIT License — WuBu Slermes Project
 */

#include "json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <stdarg.h>

/* Maximum nesting depth the recursive-descent JSON parser will accept.
 * Without a cap, deeply nested input ([[[[...]]]]) overflows the stack
 * (0xC00000FD / stack-overflow); exceeding the cap returns a parse error
 * instead. A real slermes config nests no more than ~12 levels, so 256 is
 * ample headroom while capping recursion far below any default stack. */
/* 5,120, not 256. MEASURED on this box: CPython's json scanner parses 5,000 levels and only raises RecursionError
 * at 20,000, while a 256 cap rejected legal input that no fixture happens to exercise (deepest fixture nesting is 15).
 * The recursive descent here survives 8,000 levels and dies of stack overflow at 10,000, so 5,120 covers everything
 * CPython accepts lazily while keeping ~45% headroom below the crash point. Above the cap it still returns NULL with
 * "Nesting too deep" -- a clean refusal, never a crash. */
#define JSON_MAX_DEPTH 5120

/* ================================================================
 *  Internal helpers — graceful OOM, never exit()
 * ================================================================ */

static bool oom_flag = false;

bool json_oom_occurred(void) { return oom_flag; }

static void set_oom(void) { oom_flag = true; }

static void *xmalloc(size_t sz) {
    if (oom_flag) return NULL;
    void *p = malloc(sz ? sz : 1);
    if (!p) { set_oom(); return NULL; }
    return p;
}

static void *xrealloc(void *p, size_t sz) {
    if (oom_flag) return NULL;
    void *r = realloc(p, sz ? sz : 1);
    if (!r) { set_oom(); return NULL; }
    return r;
}

static char *xstrdup(const char *s) {
    if (!s || oom_flag) return NULL;
    size_t n = strlen(s);
    char *d = (char *)xmalloc(n + 1);
    if (!d) return NULL;
    memcpy(d, s, n + 1);
    return d;
}

/* ================================================================
 *  Parser state
 * ================================================================ */

typedef struct {
    const char *pos;
    const char *end;
    const char *start;
    char *err;
    int depth;
} parse_ctx;

static void set_error(parse_ctx *ctx, const char *fmt, ...) {
    if (ctx->err) return;
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    ctx->err = xstrdup(buf);
}

static void skip_ws(parse_ctx *ctx) {
    while (ctx->pos < ctx->end && (unsigned char)*ctx->pos <= ' ') ctx->pos++;
}

static bool match(parse_ctx *ctx, char c) {
    skip_ws(ctx);
    if (ctx->pos < ctx->end && *ctx->pos == c) { ctx->pos++; return true; }
    return false;
}

/* ================================================================
 *  Low-level parsers
 * ================================================================ */

static json_t *parse_value(parse_ctx *ctx);

static json_t *parse_string(parse_ctx *ctx) {
    if (!match(ctx, '"')) { set_error(ctx, "Expected '\"'"); return NULL; }
    size_t cap = 64, len = 0;
    char *buf = (char *)xmalloc(cap);
    if (!buf) return NULL;

    while (ctx->pos < ctx->end && *ctx->pos != '"') {
        if (len >= cap - 1) {
            cap *= 2;
            char *nb = (char *)xrealloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        if (*ctx->pos == '\\') {
            ctx->pos++;
            if (ctx->pos >= ctx->end) { free(buf); set_error(ctx, "Unexpected end in escape"); return NULL; }
            switch (*ctx->pos) {
                case '"':  buf[len++] = '"';  break;
                case '\\': buf[len++] = '\\'; break;
                case '/':  buf[len++] = '/';  break;
                case 'b':  buf[len++] = '\b'; break;
                case 'f':  buf[len++] = '\f'; break;
                case 'n':  buf[len++] = '\n'; break;
                case 'r':  buf[len++] = '\r'; break;
                case 't':  buf[len++] = '\t'; break;
                case 'u': {
                    /* Basic 4-digit unicode — store as raw bytes */
                    if (ctx->pos + 4 >= ctx->end) {
                        free(buf); set_error(ctx, "Truncated \\uXXXX"); return NULL;
                    }
                    char tmp[5] = {ctx->pos[1], ctx->pos[2], ctx->pos[3], ctx->pos[4], 0};
                    long cp = strtol(tmp, NULL, 16);
                    ctx->pos += 4;
                    /* Handle surrogate pairs (U+D800-U+DBFF high + U+DC00-U+DFFF low) */
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        /* ctx->pos points to 4th hex digit. Low surrogate \uXXXX starts at ctx->pos+1
                         * The while loop does ctx->pos++ after the switch, so we advance by 6
                         * to land on the closing quote after the loop increment. */
                        if (ctx->pos + 7 <= ctx->end && ctx->pos[1] == '\\' && ctx->pos[2] == 'u') {
                            char lo_tmp[5] = {ctx->pos[3], ctx->pos[4], ctx->pos[5], ctx->pos[6], 0};
                            long lo = strtol(lo_tmp, NULL, 16);
                            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                                cp = 0x10000 + (cp - 0xD800) * 0x400 + (lo - 0xDC00);
                                ctx->pos += 6; /* loop does ++, total +7 past current digit + \uXXXX */
                                goto encode_cp;
                            }
                        }
                        /* Invalid/low surrogate pair — replace with U+FFFD */
                        cp = 0xFFFD;
                    } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                        /* Lone low surrogate — replace with U+FFFD */
                        cp = 0xFFFD;
                    }
                  encode_cp:
                    if (cp < 128) buf[len++] = (char)cp;
                    else if (cp < 0x800) {
                        buf[len++] = (char)(0xC0 | (cp >> 6));
                        buf[len++] = (char)(0x80 | (cp & 0x3F));
                    } else if (cp < 0x10000) {
                        buf[len++] = (char)(0xE0 | (cp >> 12));
                        buf[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
                        buf[len++] = (char)(0x80 | (cp & 0x3F));
                    } else {
                        buf[len++] = (char)(0xF0 | (cp >> 18));
                        buf[len++] = (char)(0x80 | ((cp >> 12) & 0x3F));
                        buf[len++] = (char)(0x80 | ((cp >> 6) & 0x3F));
                        buf[len++] = (char)(0x80 | (cp & 0x3F));
                    }
                    break;
                }
                default: buf[len++] = *ctx->pos; break;
            }
        } else {
            buf[len++] = *ctx->pos;
        }
        ctx->pos++;
    }
    buf[len] = '\0';
    if (!match(ctx, '"')) { free(buf); set_error(ctx, "Unterminated string"); return NULL; }

    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) { free(buf); return NULL; }
    n->type = JSON_STRING;
    n->str_val = buf;
    n->str_len = len;   /* decoded byte count, NOT strlen: \u0000 is a legal member of the string */
    return n;
}

/* Route all double formatting through json_float_repr(), which is the existing
 * byte-for-byte CPython float-repr (see its full comment below). That keeps
 * integral values as "1.0"/"0.0" (CPython json.dumps keeps the .0) and avoids
 * the old "%.0f"/"%.17g" heuristic. json.h already declares json_float_repr,
 * so no forward declaration is needed here. */
static void json_double_text(char *buf, size_t cap, double v) {
    json_float_repr(v, buf, cap);
}

/* CPython's repr() of a float, byte for byte.
 *
 * Python json.dumps() renders a float through float.__repr__, i.e. David Gay's
 * shortest round-tripping digits (whatsnew/3.1), so `%.17g` is the WRONG text
 * for almost every non-integral value: 0.1 becomes "0.10000000000000001" and a
 * percentage like 100/3*100 becomes "33.333333333333336" instead of
 * "33.33333333333333". Any port that writes a double into a gate-visible JSON
 * payload diverges on the text even when the value is right.
 *
 * Rules taken from CPython's Python/pystrtod.c format_float_short(), case 'r':
 *   decpt = position of the decimal point in the shortest digit string
 *   use_exp = decpt <= -4 || decpt > 16
 *   exp     = decpt - 1, printed with "%+.02d" ("e+16", "e-05")
 *   add_dot_0_if_integer: a fixed-format integral value keeps one fractional
 *   digit ("100.0", "1e+16" → exponential so no dot needed)
 *
 * Shortest digits: try %.*e for precision 1..17 and take the first that
 * strtod() parses back to the same double -- exactly the property Gay's dtoa
 * guarantees, at 17 attempts in the worst case.
 */
int json_float_repr(double v, char *buf, size_t cap) {
    if (!buf || cap == 0) return 0;
    if (isnan(v)) { snprintf(buf, cap, "NaN"); return (int)strlen(buf); }
    if (isinf(v)) { snprintf(buf, cap, v < 0 ? "-Infinity" : "Infinity"); return (int)strlen(buf); }
    if (v == 0.0) {
        /* -0.0 keeps its sign in Python's repr. */
        snprintf(buf, cap, signbit(v) ? "-0.0" : "0.0");
        return (int)strlen(buf);
    }
    int neg = v < 0;
    double a = neg ? -v : v;
    char sci[64] = {0};
    int exp10 = 0;
    int found = 0;
    for (int p = 1; p <= 17; p++) {
        snprintf(sci, sizeof sci, "%.*e", p - 1, a);
        if (strtod(sci, NULL) == a) { found = 1; break; }
    }
    if (!found) snprintf(sci, sizeof sci, "%.16e", a);
    /* sci is "<d>[.<rest>]e[+-]<exp>" -- split into digits + exponent. */
    char digits[32];
    size_t nd = 0;
    char *p = sci;
    while (*p && *p != 'e' && *p != 'E') {
        if (*p >= '0' && *p <= '9') {
            /* skip a leading zero only when it is the lone integer digit (0.xxx) */
            if (nd == 0 && *p == '0') { p++; continue; }
            if (nd < sizeof(digits) - 1) digits[nd++] = *p;
        }
        p++;
    }
    digits[nd] = 0;
    while (nd > 1 && digits[nd - 1] == '0') digits[--nd] = 0;   /* shortest form */
    if (p && (*p == 'e' || *p == 'E')) exp10 = (int)strtol(p + 1, NULL, 10);
    int decpt = exp10 + 1;

    char *o = buf;
    size_t left = cap;
    if (neg) { if (left < 2) return 0; *o++ = '-'; left--; }
    int use_exp = (decpt <= -4 || decpt > 16);
    if (use_exp) {
        /* "%.1s" would print ONE character and drop the rest of the digits --
         * that turned 1.7976931348623157e+308 into "1e+308". Print the first
         * digit, then the remainder after a point. */
        char mant[40];
        size_t dl = strlen(digits);
        if (dl > 1) snprintf(mant, sizeof mant, "%c.%s", digits[0], digits + 1);
        else snprintf(mant, sizeof mant, "%c", digits[0]);
        int n = snprintf(o, left, "%se%+03d", mant, decpt - 1);
        if (n < 0 || (size_t)n >= left) return 0;
        return (int)(o - buf) + n;
    }
    if (decpt <= 0) {
        int n = snprintf(o, left, "0.");
        if (n < 0 || (size_t)n >= left) return 0;
        o += n; left -= (size_t)n;
        for (int i = 0; i < -decpt; i++) {
            if (left < 2) return 0;
            *o++ = '0'; left--;
        }
        n = snprintf(o, left, "%s", digits);
        if (n < 0 || (size_t)n >= left) return 0;
        return (int)(o - buf) + n;
    }
    size_t dlen = strlen(digits);
    if ((size_t)decpt >= dlen) {
        /* integral: digits, zero padding, then ".0" */
        int n = snprintf(o, left, "%s", digits);
        if (n < 0 || (size_t)n >= left) return 0;
        o += n; left -= (size_t)n;
        for (size_t i = dlen; i < (size_t)decpt; i++) {
            if (left < 2) return 0;
            *o++ = '0'; left--;
        }
        n = snprintf(o, left, ".0");
        if (n < 0 || (size_t)n >= left) return 0;
        return (int)(o - buf) + n;
    }
    int n = snprintf(o, left, "%.*s.%s", decpt, digits, digits + decpt);
    if (n < 0 || (size_t)n >= left) return 0;
    return (int)(o - buf) + n;
}


static json_t *parse_number(parse_ctx *ctx) {
    const char *start = ctx->pos;
    if (*ctx->pos == '-') ctx->pos++;
    while (ctx->pos < ctx->end && isdigit((unsigned char)*ctx->pos)) ctx->pos++;
    if (ctx->pos < ctx->end && *ctx->pos == '.') {
        ctx->pos++;
        while (ctx->pos < ctx->end && isdigit((unsigned char)*ctx->pos)) ctx->pos++;
    }
    if (ctx->pos < ctx->end && (*ctx->pos == 'e' || *ctx->pos == 'E')) {
        ctx->pos++;
        if (ctx->pos < ctx->end && (*ctx->pos == '+' || *ctx->pos == '-')) ctx->pos++;
        while (ctx->pos < ctx->end && isdigit((unsigned char)*ctx->pos)) ctx->pos++;
    }

    size_t len = (size_t)(ctx->pos - start);
    char tmp[128];
    if (len >= sizeof(tmp)) { set_error(ctx, "Number too long"); return NULL; }
    memcpy(tmp, start, len);
    tmp[len] = '\0';

    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) return NULL;
    n->type = JSON_NUMBER;
    n->num_val = strtod(tmp, NULL);
    n->int_lit = (strchr(tmp, '.') == NULL && strchr(tmp, 'e') == NULL
                  && strchr(tmp, 'E') == NULL);
    return n;
}

static json_t *parse_array(parse_ctx *ctx) {
    if (++ctx->depth > JSON_MAX_DEPTH) { set_error(ctx, "Nesting too deep (max %d)", JSON_MAX_DEPTH); ctx->depth--; return NULL; }
    json_t *arr = (json_t *)calloc(1, sizeof(json_t));
    if (!arr) { ctx->depth--; return NULL; }
    arr->type = JSON_ARRAY;
    arr->c.items = NULL;
    arr->c.keys = NULL;
    arr->c.count = 0;

    /* Empty container: MUST decrease depth before returning. Leaking it here turned the counter into a
     * per-DOCUMENT tally of empty [] / {} instead of a nesting measure, so a document with ~250 of them failed to
     * parse with "Nesting too deep" -- measured as relay_metrics_flow2 losing one case (513 lineages, each with
     * "open": []). */
    if (match(ctx, ']')) { ctx->depth--; return arr; }

    do {
        json_t *val = parse_value(ctx);
        if (!val) { json_free(arr); return NULL; }
        json_append(arr, val);
    } while (match(ctx, ','));

    if (!match(ctx, ']')) {
        set_error(ctx, "Expected ']' or ',' in array");
        json_free(arr);
        return NULL;
    }
    ctx->depth--;
    return arr;
}

static json_t *parse_object(parse_ctx *ctx) {
    if (++ctx->depth > JSON_MAX_DEPTH) { set_error(ctx, "Nesting too deep (max %d)", JSON_MAX_DEPTH); ctx->depth--; return NULL; }
    json_t *obj = (json_t *)calloc(1, sizeof(json_t));
    if (!obj) { ctx->depth--; return NULL; }
    obj->type = JSON_OBJECT;
    obj->c.items = NULL;
    obj->c.keys = NULL;
    obj->c.count = 0;

    if (match(ctx, '}')) { ctx->depth--; return obj; }  /* same leak as the empty-array path above */

    do {
        json_t *key = parse_string(ctx);
        if (!key) { json_free(obj); return NULL; }
        if (!match(ctx, ':')) {
            json_free(key); json_free(obj);
            set_error(ctx, "Expected ':' after object key");
            return NULL;
        }
        json_t *val = parse_value(ctx);
        if (!val) { json_free(key); json_free(obj); return NULL; }

        json_set(obj, key->str_val, val);
        json_free(key);
    } while (match(ctx, ','));

    if (!match(ctx, '}')) {
        set_error(ctx, "Expected '}' or ',' in object");
        json_free(obj);
        return NULL;
    }
    ctx->depth--;
    return obj;
}

static json_t *parse_value(parse_ctx *ctx) {
    skip_ws(ctx);
    if (ctx->pos >= ctx->end) { set_error(ctx, "Unexpected end of input"); return NULL; }
    switch (*ctx->pos) {
        case '"': return parse_string(ctx);
        case '{': ctx->pos++; return parse_object(ctx);
        case '[': ctx->pos++; return parse_array(ctx);
        case 't': case 'f': {
            json_t *n = (json_t *)calloc(1, sizeof(json_t));
            if (!n) return NULL;
            n->type = JSON_BOOL;
            if (strncmp(ctx->pos, "true", 4) == 0) { n->bool_val = true; ctx->pos += 4; }
            else if (strncmp(ctx->pos, "false", 5) == 0) { n->bool_val = false; ctx->pos += 5; }
            else { free(n); set_error(ctx, "Expected 'true' or 'false'"); return NULL; }
            return n;
        }
        case 'n': {
            json_t *n = (json_t *)calloc(1, sizeof(json_t));
            if (!n) return NULL;
            n->type = JSON_NULL;
            if (strncmp(ctx->pos, "null", 4) != 0) { free(n); set_error(ctx, "Expected 'null'"); return NULL; }
            ctx->pos += 4;
            return n;
        }
        default:
            /* Python's json.loads accepts Infinity / -Infinity / NaN; strict JSON does not, but the fixtures and
             * the product both speak CPython's dialect, so the parser has to as well. Without this, 12 cases in
             * w33_portabilit_b54bb9 failed to parse, the harness skipped them silently, and the area reported
             * "case count changed: 157 -> 145". */
            if ((size_t)(ctx->end - ctx->pos) >= 8 && !strncmp(ctx->pos, "Infinity", 8)) {
                ctx->pos += 8;
                json_t *n = (json_t *)calloc(1, sizeof(json_t));
                if (!n) return NULL;
                n->type = JSON_NUMBER; n->num_val = INFINITY;
                return n;
            }
            if ((size_t)(ctx->end - ctx->pos) >= 9 && !strncmp(ctx->pos, "-Infinity", 9)) {
                ctx->pos += 9;
                json_t *n = (json_t *)calloc(1, sizeof(json_t));
                if (!n) return NULL;
                n->type = JSON_NUMBER; n->num_val = -INFINITY;
                return n;
            }
            if ((size_t)(ctx->end - ctx->pos) >= 3 && !strncmp(ctx->pos, "NaN", 3)) {
                ctx->pos += 3;
                json_t *n = (json_t *)calloc(1, sizeof(json_t));
                if (!n) return NULL;
                n->type = JSON_NUMBER; n->num_val = NAN;
                return n;
            }
            if (*ctx->pos == '-' || isdigit((unsigned char)*ctx->pos)) return parse_number(ctx);
            set_error(ctx, "Unexpected character '%c'", *ctx->pos);
            return NULL;
    }
}

/* Port of Python agent/google_oauth.py:parse(). */
/* ================================================================
 *  Public API: Parse
 * ================================================================ */

json_t *json_parse(const char *input, char **error_msg) {
    oom_flag = false;
    if (!input) { if (error_msg) *error_msg = xstrdup("NULL input"); return NULL; }
    parse_ctx ctx;
    ctx.pos = input;
    ctx.end = input + strlen(input);
    ctx.start = input;
    ctx.err = NULL;
    ctx.depth = 0;

    json_t *result = parse_value(&ctx);
    skip_ws(&ctx);

    if (ctx.err || ctx.pos < ctx.end) {
        if (!result && !ctx.err) set_error(&ctx, "Parse failed");
        if (result) { json_free(result); result = NULL; }
    }

    if (error_msg && ctx.err) *error_msg = ctx.err;
    else free(ctx.err);
    return result;
}

json_t *json_parse_file(const char *path, char **error_msg) {
    oom_flag = false;
    if (!path) { if (error_msg) *error_msg = xstrdup("NULL path"); return NULL; }
    FILE *f = fopen(path, "rb");
    if (!f) { if (error_msg) *error_msg = xstrdup("Cannot open file"); return NULL; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); if (error_msg) *error_msg = xstrdup("Cannot stat file"); return NULL; }
    char *buf = (char *)xmalloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[n] = '\0';

    json_t *result = json_parse(buf, error_msg);
    free(buf);
    return result;
}

/* ================================================================
 *  Public API: Builders
 * ================================================================ */

json_t *json_null(void) {
    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) return NULL;
    n->type = JSON_NULL;
    return n;
}

json_t *json_bool(bool val) {
    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) return NULL;
    n->type = JSON_BOOL;
    n->bool_val = val;
    return n;
}

json_t *json_number(double val) {
    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) return NULL;
    n->type = JSON_NUMBER;
    n->num_val = val;
    return n;
}

json_t *json_number_int(double val) {
    json_t *n = json_number(val);
    if (n) n->int_lit = true;
    return n;
}

json_t *json_string_n(const char *val, size_t len) {
    json_t *n = calloc(1, sizeof(*n));
    if (!n) return NULL;
    n->type = JSON_STRING;
    n->str_val = malloc(len + 1);
    if (!n->str_val) { free(n); return NULL; }
    if (len) memcpy(n->str_val, val, len);
    n->str_val[len] = '\0';
    n->str_len = len;
    return n;
}

json_t *json_string(const char *val) {
    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) return NULL;
    n->type = JSON_STRING;
    n->str_val = xstrdup(val ? val : "");
    n->str_len = strlen(n->str_val);
    return n;
}

json_t *json_array(void) {
    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) return NULL;
    n->type = JSON_ARRAY;
    n->c.items = NULL;
    n->c.keys = NULL;
    n->c.count = 0;
    return n;
}

json_t *json_object(void) {
    json_t *n = (json_t *)calloc(1, sizeof(json_t));
    if (!n) return NULL;
    n->type = JSON_OBJECT;
    n->c.items = NULL;
    n->c.keys = NULL;
    n->c.count = 0;
    return n;
}

/* ================================================================
 *  Public API: Array ops
 * ================================================================ */

/* PoP: json_append @ slermes_cli/pty_session.py:append */
/* PoP: json_append @ tools/environments/base.py:append */
void json_append(json_t *arr, json_t *item) {
    if (!arr || !item || arr->type != JSON_ARRAY || oom_flag) return;
    size_t i = arr->c.count;
    json_t **ni = (json_t **)xrealloc(arr->c.items, (i + 1) * sizeof(json_t *));
    if (!ni) return;
    arr->c.items = ni;
    arr->c.items[i] = item;
    arr->c.count = i + 1;
}

/* Port of Python tools/browser_camofox.py:_get(). */
/* Port of Python gateway/platform_registry.py:get(). */
json_t *json_get(const json_t *arr, size_t index) {
    if (!arr || arr->type != JSON_ARRAY || index >= arr->c.count) return NULL;
    return arr->c.items[index];
}

size_t json_len(const json_t *arr) {
    if (!arr || arr->type != JSON_ARRAY) return 0;
    return arr->c.count;
}

/* Port of Python gateway/platforms/weixin.py:set(). */
/* ================================================================
 *  Public API: Object ops
 * ================================================================ */

void json_set(json_t *obj, const char *key, json_t *val) {
    if (!obj || !key || !val || obj->type != JSON_OBJECT || oom_flag) return;
    /* Replace existing key */
    for (size_t i = 0; i < obj->c.count; i++) {
        if (strcmp(obj->c.keys[i], key) == 0) {
            json_free(obj->c.items[i]);
            obj->c.items[i] = val;
            return;
        }
    }
    /* New key */
    size_t i = obj->c.count;
    char **nk = (char **)xrealloc(obj->c.keys, (i + 1) * sizeof(char *));
    json_t **ni = (json_t **)xrealloc(obj->c.items, (i + 1) * sizeof(json_t *));
    if (!nk || !ni) return;
    obj->c.keys = nk;
    obj->c.items = ni;
    obj->c.keys[i] = xstrdup(key);
    obj->c.items[i] = val;
    obj->c.count = i + 1;
}

/* Remove a key from an object in place (Python dict.pop(key, None)). */
bool json_obj_del(json_t *obj, const char *key) {
    if (!obj || !key || obj->type != JSON_OBJECT) return false;
    for (size_t i = 0; i < obj->c.count; i++) {
        if (obj->c.keys[i] && strcmp(obj->c.keys[i], key) == 0) {
            free(obj->c.keys[i]);
            json_free(obj->c.items[i]);
            for (size_t j = i; j + 1 < obj->c.count; j++) {
                obj->c.keys[j] = obj->c.keys[j + 1];
                obj->c.items[j] = obj->c.items[j + 1];
            }
            obj->c.count--;
            return true;
        }
    }
    return false;
}

/* PoP: json_obj_get @ agent/auxiliary_client.py:_obj_get */
json_t *json_obj_get(const json_t *obj, const char *key) {
    if (!obj || !key || obj->type != JSON_OBJECT) return NULL;
    for (size_t i = 0; i < obj->c.count; i++)
        if (strcmp(obj->c.keys[i], key) == 0)
            return obj->c.items[i];
    return NULL;
}

const char *json_get_str(const json_t *obj, const char *key, const char *def) {
    /* An EMPTY key on a STRING node means "this node's own value", not "look up key '' in an object".
     *
     * 38 call sites in this tree read a string that way -- `json_get_str(node, "", def)` -- because that is the
     * natural spelling when the value is already in hand rather than nested. Without this branch it always
     * returned `def`, since json_obj_get() only searches JSON_OBJECT members: a mention-pattern list collected
     * ZERO patterns, and message text read this way was always "". An object node with key "" still falls
     * through to json_obj_get (no object carries that key), so the change cannot alter object lookups. */
    if (obj && obj->type == JSON_STRING && key && key[0] == '\0')
        return obj->str_val ? obj->str_val : def;
    json_t *v = json_obj_get(obj, key);
    if (!v || v->type != JSON_STRING) return def;
    return v->str_val;
}

double json_get_num(const json_t *obj, const char *key, double def) {
    json_t *v = json_obj_get(obj, key);
    if (!v) return def;
    if (v->type == JSON_NUMBER) return v->num_val;
    /* Coerce string to number (LLM often returns "42" instead of 42) */
    if (v->type == JSON_STRING && v->str_val) {
        char *end = NULL;
        double val = strtod(v->str_val, &end);
        if (end != v->str_val && *end == '\0')
            return val;
    }
    return def;
}

bool json_get_bool(const json_t *obj, const char *key, bool def) {
    json_t *v = json_obj_get(obj, key);
    if (!v) return def;
    if (v->type == JSON_BOOL) return v->bool_val;
    /* Coerce string "true"/"false" to bool (LLM often returns string literals) */
    if (v->type == JSON_STRING && v->str_val) {
        if (strcasecmp(v->str_val, "true") == 0) return true;
        if (strcasecmp(v->str_val, "false") == 0) return false;
    }
    return def;
}

/* ================================================================
 *  JSON Pointer (RFC 6901)
 * ================================================================
 * Traverse a JSON document along a JSON Pointer path.
 * Supports: /key, /key/nested, /array/0/index, /escaped~0~1
 * Returns the referenced node or NULL if path doesn't exist.
 * The root pointer "" returns the root node itself.
 * Non-empty paths must start with '/'. */

static const char *unescape_token(const char *start, size_t len,
                                   char *buf, size_t cap) {
    size_t j = 0;
    for (size_t i = 0; i < len && j < cap - 1; i++) {
        if (start[i] == '~' && i + 1 < len) {
            if (start[i + 1] == '0') { buf[j++] = '~'; i++; }
            else if (start[i + 1] == '1') { buf[j++] = '/'; i++; }
            else { buf[j++] = '~'; }
        } else {
            buf[j++] = start[i];
        }
    }
    buf[j] = '\0';
    return buf;
}

json_t *json_pointer_get(const json_t *root, const char *path) {
    if (!root || !path) return NULL;

    /* Empty pointer → root */
    if (*path == '\0') return (json_t *)root;

    /* Path must start with '/' */
    if (*path != '/') return NULL;

    const json_t *cur = root;
    const char *p = path + 1; /* skip leading '/' */

    while (*p && cur) {
        /* Find end of current token */
        const char *end = p;
        while (*end && *end != '/') end++;
        size_t tok_len = (size_t)(end - p);

        if (cur->type == JSON_OBJECT) {
            char key[256];
            unescape_token(p, tok_len, key, sizeof(key));
            cur = json_obj_get(cur, key);
        } else if (cur->type == JSON_ARRAY) {
            /* Parse array index */
            char idx_buf[32];
            size_t cp = tok_len < sizeof(idx_buf) - 1 ? tok_len : sizeof(idx_buf) - 1;
            memcpy(idx_buf, p, cp);
            idx_buf[cp] = '\0';
            char *endp = NULL;
            long idx = strtol(idx_buf, &endp, 10);
            if (endp == idx_buf || idx < 0 || (size_t)idx >= json_len(cur))
                return NULL;
            cur = json_get(cur, (size_t)idx);
        } else {
            /* Scalar — can't descend further */
            return NULL;
        }

        p = end;
        if (*p == '/') p++;
    }

    return (json_t *)cur;
}

/* ================================================================
 *  Serialization
 * ================================================================ */

typedef struct {
    char *buf;
    size_t cap;
    size_t len;
    bool oom;
} ser_ctx;

static void ser_putc(ser_ctx *s, char c) {
    if (s->oom) return;
    if (s->len + 1 >= s->cap) {
        s->cap = s->cap ? s->cap * 2 : 256;
        char *nb = (char *)realloc(s->buf, s->cap);
        if (!nb) { s->oom = true; return; }
        s->buf = nb;
    }
    s->buf[s->len++] = c;
}

static void ser_puts(ser_ctx *s, const char *str) {
    if (s->oom || !str) return;
    while (*str) ser_putc(s, *str++);
}

static void ser_put_escaped_n(ser_ctx *s, const char *str, size_t len) {
    ser_putc(s, '"');
    for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)str[i];
        switch (ch) {
            case 0:    ser_puts(s, "\\u0000"); break;   /* a NUL inside a string is a legal member, not a terminator */
            case '"':  ser_puts(s, "\\\""); break;
            case '\\': ser_puts(s, "\\\\"); break;
            case '\b': ser_puts(s, "\\b");  break;
            case '\f': ser_puts(s, "\\f");  break;
            case '\n': ser_puts(s, "\\n");  break;
            case '\r': ser_puts(s, "\\r");  break;
            case '\t': ser_puts(s, "\\t");  break;
            default:
                if (ch < 32) { char esc[8]; snprintf(esc, sizeof(esc), "\\u%04x", ch); ser_puts(s, esc); }
                else ser_putc(s, (char)ch);
                break;
        }
    }
    ser_putc(s, '"');
}

static void ser_number_node(ser_ctx *s, const json_t *v) {
    char tmp[64];
    if (v->int_lit && v->num_val == v->num_val && v->num_val > -9.0e15 && v->num_val < 9.0e15) {
        if (v->num_val == 0.0 && signbit(v->num_val)) snprintf(tmp, sizeof(tmp), "0");
        else snprintf(tmp, sizeof(tmp), "%.0f", v->num_val);
        ser_puts(s, tmp);
        return;
    }
    json_double_text(tmp, sizeof(tmp), v->num_val);
    ser_puts(s, tmp);
}

static void ser_node(ser_ctx *s, const json_t *n, int depth, int indent) {
    if (!n) { ser_puts(s, "null"); return; }
    switch (n->type) {
        case JSON_NULL:  ser_puts(s, "null"); break;
        case JSON_BOOL:  ser_puts(s, n->bool_val ? "true" : "false"); break;
        case JSON_NUMBER: {
            ser_number_node(s, n);
            break;
        }
        case JSON_STRING: ser_put_escaped_n(s, n->str_val, n->str_len); break;
        case JSON_ARRAY: {
            ser_putc(s, '[');
            int new_indent = indent > 0 ? depth + 1 : 0;
            for (size_t i = 0; i < n->c.count; i++) {
                if (i > 0) ser_putc(s, ',');
                if (indent > 0) { ser_putc(s, '\n'); for (int j = 0; j < new_indent * indent; j++) ser_putc(s, ' '); }
                ser_node(s, n->c.items[i], depth + 1, indent);
            }
            if (indent > 0 && n->c.count > 0) { ser_putc(s, '\n'); for (int j = 0; j < depth * indent; j++) ser_putc(s, ' '); }
            ser_putc(s, ']');
            break;
        }
        case JSON_OBJECT: {
            ser_putc(s, '{');
            int new_indent = indent > 0 ? depth + 1 : 0;
            for (size_t i = 0; i < n->c.count; i++) {
                if (i > 0) ser_putc(s, ',');
                if (indent > 0) { ser_putc(s, '\n'); for (int j = 0; j < new_indent * indent; j++) ser_putc(s, ' '); }
                ser_put_escaped_n(s, n->c.keys[i], strlen(n->c.keys[i]));
                ser_puts(s, indent > 0 ? ": " : ":");
                ser_node(s, n->c.items[i], depth + 1, indent);
            }
            if (indent > 0 && n->c.count > 0) { ser_putc(s, '\n'); for (int j = 0; j < depth * indent; j++) ser_putc(s, ' '); }
            ser_putc(s, '}');
            break;
        }
    }
}


/* === json.dumps() default flavour ==========================================================
 * Python's json.dumps(obj) is what web.json_response serialises, so any port whose observable output is the RESPONSE
 * BODY must produce this exact text: separators ", " and ": ", and ensure_ascii=True (every non-ASCII code point
 * escaped as \\uXXXX, surrogate pairs above the BMP). json_serialize() is compact and leaves UTF-8 raw, which is a
 * different string -- measured on the OpenAI error envelope: py '{"error": {"message": "...", ...}}' vs c the object
 * itself, so the gate could not compare them at all.
 */
typedef struct { char *p; size_t n, cap; int oom, ascii; } dmp_t;

static void dmp_put(dmp_t *d, const char *s, size_t n) {
    if (d->oom) return;
    if (d->n + n + 1 > d->cap) {
        size_t cap = d->cap ? d->cap : 128;
        while (cap < d->n + n + 1) cap *= 2;
        char *q = realloc(d->p, cap);
        if (!q) { d->oom = 1; return; }
        d->p = q; d->cap = cap;
    }
    if (n) memcpy(d->p + d->n, s, n);
    d->n += n;
    d->p[d->n] = '\0';
}
static void dmp_puts(dmp_t *d, const char *s) { dmp_put(d, s, strlen(s)); }

static void dmp_escape(dmp_t *d, const char *s, size_t len) {
    dmp_put(d, "\"", 1);
    for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)s[i];
        if (ch == '"')  { dmp_puts(d, "\\\""); continue; }
        if (ch == '\\') { dmp_puts(d, "\\\\"); continue; }
        if (ch == '\n') { dmp_puts(d, "\\n"); continue; }
        if (ch == '\r') { dmp_puts(d, "\\r"); continue; }
        if (ch == '\t') { dmp_puts(d, "\\t"); continue; }
        if (ch == '\b') { dmp_puts(d, "\\b"); continue; }
        if (ch == '\f') { dmp_puts(d, "\\f"); continue; }
        if (ch < 0x20 || ch == 0x7f) { char e[8]; snprintf(e, sizeof(e), "\\u%04x", ch); dmp_puts(d, e); continue; }
        if (ch < 0x80) { dmp_put(d, (const char *)&ch, 1); continue; }
        /* ensure_ascii=False (json.dumps(..., ensure_ascii=False)): leave the UTF-8 bytes raw. Python only
         * escapes what json.dumps escapes by default, so any port whose observable is ensure_ascii=False text
         * (tool bridge sections, broad prompt payloads) must NOT get \\uXXXX here. */
        if (!d->ascii) {
            size_t used = 1;
            if ((ch & 0xE0) == 0xC0) used = 2;
            else if ((ch & 0xF0) == 0xE0) used = 3;
            else if ((ch & 0xF8) == 0xF0) used = 4;
            if (i + used <= len) { dmp_put(d, s + i, used); i += used - 1; continue; }
        }
        /* ensure_ascii: decode UTF-8, re-encode as \\uXXXX (surrogate pair when above U+FFFF) */
        unsigned cp = 0; size_t used = 1;
        if ((ch & 0xE0) == 0xC0 && i + 1 < len) { cp = ((unsigned)(ch & 0x1F) << 6) | (s[i+1] & 0x3F); used = 2; }
        else if ((ch & 0xF0) == 0xE0 && i + 2 < len) { cp = ((unsigned)(ch & 0x0F) << 12) | ((unsigned)(s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F); used = 3; }
        else if ((ch & 0xF8) == 0xF0 && i + 3 < len) { cp = ((unsigned)(ch & 0x07) << 18) | ((unsigned)(s[i+1] & 0x3F) << 12) | ((unsigned)(s[i+2] & 0x3F) << 6) | (s[i+3] & 0x3F); used = 4; }
        else { char e[8]; snprintf(e, sizeof(e), "\\u%04x", ch); dmp_puts(d, e); continue; }
        i += used - 1;
        if (cp <= 0xFFFF) { char e[8]; snprintf(e, sizeof(e), "\\u%04x", cp); dmp_puts(d, e); }
        else {
            unsigned v = cp - 0x10000; char e[16];
            snprintf(e, sizeof(e), "\\u%04x\\u%04x", 0xD800 + (v >> 10), 0xDC00 + (v & 0x3FF));
            dmp_puts(d, e);
        }
    }
    dmp_put(d, "\"", 1);
}

static void dmp_number(dmp_t *d, double v) {
    char tmp[64];
    json_double_text(tmp, sizeof(tmp), v);
    dmp_puts(d, tmp);
}

static void dmp_number_node(dmp_t *d, const json_t *v) {
    char tmp[64];
    if (v->int_lit && v->num_val == v->num_val && v->num_val > -9.0e15 && v->num_val < 9.0e15) {
        if (v->num_val == 0.0 && signbit(v->num_val)) snprintf(tmp, sizeof(tmp), "0");
        else snprintf(tmp, sizeof(tmp), "%.0f", v->num_val);
        dmp_puts(d, tmp);
        return;
    }
    json_double_text(tmp, sizeof(tmp), v->num_val);
    dmp_puts(d, tmp);
}

static void dmp_node(dmp_t *d, const json_t *v) {
    if (!v) { dmp_puts(d, "null"); return; }
    switch (v->type) {
        case JSON_NULL: dmp_puts(d, "null"); break;
        case JSON_BOOL: dmp_puts(d, v->bool_val ? "true" : "false"); break;
        case JSON_NUMBER: dmp_number_node(d, v); break;
        case JSON_STRING: dmp_escape(d, v->str_val, v->str_len); break;
        case JSON_ARRAY:
            dmp_put(d, "[", 1);
            for (size_t i = 0; i < v->c.count; i++) {
                if (i) dmp_puts(d, ", ");
                dmp_node(d, v->c.items[i]);
            }
            dmp_put(d, "]", 1);
            break;
        case JSON_OBJECT:
            dmp_put(d, "{", 1);
            for (size_t i = 0; i < v->c.count; i++) {
                if (i) dmp_puts(d, ", ");
                dmp_escape(d, v->c.keys[i], strlen(v->c.keys[i]));
                dmp_puts(d, ": ");
                dmp_node(d, v->c.items[i]);
            }
            dmp_put(d, "}", 1);
            break;
        default: dmp_puts(d, "null"); break;
    }
}

/* Shared walker: ascii=1 gives json.dumps()' default text, ascii=0 gives ensure_ascii=False. */
static char *dmp_run(const json_t *node, int ascii) {
    dmp_t d; memset(&d, 0, sizeof d);
    d.ascii = ascii;
    dmp_node(&d, node);
    if (d.oom) { free(d.p); return NULL; }
    if (!d.p) { d.p = malloc(1); if (d.p) d.p[0] = '\0'; }
    return d.p;
}

char *json_dumps_default(const json_t *node) { return dmp_run(node, 1); }

/* json.dumps(obj, ensure_ascii=False): same separators, UTF-8 left raw instead of escaped as \uXXXX. */
char *json_dumps_utf8(const json_t *node) { return dmp_run(node, 0); }

char *json_serialize(const json_t *node) {
    ser_ctx s = {NULL, 0, 0, false};
    ser_node(&s, node, 0, 0);
    ser_putc(&s, '\0');
    if (s.oom) { free(s.buf); set_oom(); return xstrdup("null"); }
    return s.buf ? s.buf : xstrdup("null");
}

char *json_serialize_pretty(const json_t *node, int indent) {
    ser_ctx s = {NULL, 0, 0, false};
    ser_node(&s, node, 0, indent > 0 ? indent : 2);
    ser_putc(&s, '\0');
    if (s.oom) { free(s.buf); set_oom(); return xstrdup("null"); }
    return s.buf ? s.buf : xstrdup("null");
}

/* === Public string escaping (shared by all ports) === */
char *json_escape_string(const char *s)
{
    if (!s) s = "";
    /* Two surrounding quotes + NUL; the old need=1 budgeted one quote and
     * malloc(need+1) wrote the terminator 1 byte past the block (heap
     * corruption in every caller — found via canary shim in gateway_flow). */
    size_t need = 2;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '"' || c == '\\') need += 2;
        else if (c == '\n') need += 2;
        else if (c == '\r') need += 2;
        else if (c == '\t') need += 2;
        else if (c < 0x20) need += 6;
        else need += 1;
    }
    char *out = (char *)malloc(need + 1);
    if (!out) return NULL;
    char *q = out;
    *q++ = '"';
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '"')        { *q++ = '\\'; *q++ = '"'; }
        else if (c == '\\')  { *q++ = '\\'; *q++ = '\\'; }
        else if (c == '\n')  { *q++ = '\\'; *q++ = 'n'; }
        else if (c == '\r')  { *q++ = '\\'; *q++ = 'r'; }
        else if (c == '\t')  { *q++ = '\\'; *q++ = 't'; }
        else if (c < 0x20)   { q += snprintf(q, 7, "\\u%04x", c); }
        else *q++ = (char)c;
    }
    *q++ = '"';
    *q = '\0';
    return out;
}

/* ================================================================
 *  Copy / Free
 * ================================================================ */

json_t *json_copy(const json_t *node) {
    if (!node) return NULL;
    switch (node->type) {
        case JSON_NULL:  return json_null();
        case JSON_BOOL:  return json_bool(node->bool_val);
        case JSON_NUMBER: {
            json_t *c = json_number(node->num_val);
            if (c) c->int_lit = node->int_lit;
            return c;
        }
        case JSON_STRING: return json_string_n(node->str_val, node->str_len);
        case JSON_ARRAY: {
            json_t *c = json_array();
            if (!c) return NULL;
            for (size_t i = 0; i < node->c.count; i++)
                json_append(c, json_copy(node->c.items[i]));
            return c;
        }
        case JSON_OBJECT: {
            json_t *c = json_object();
            if (!c) return NULL;
            for (size_t i = 0; i < node->c.count; i++)
                json_set(c, node->c.keys[i], json_copy(node->c.items[i]));
            return c;
        }
        default: return json_null();
    }
}

#ifdef JSON_POISON_FREE
/* Destroy json-owned memory on free, so a dangling borrow into a freed node fails EVERY run instead of roughly
 * one run in ten. Only json's own buffers are touched: libc-owned memory (strdup, getline) keeps the real
 * allocator, so no ownership rule changes and nothing else can break. Build gates with -DJSON_POISON_FREE to use
 * it (tests/watercup/poison_sweep.py does this per area). */
#define JSON_POISON_BYTE 0xA5
static void json_poison(void *p, size_t n) { if (p && n) memset(p, JSON_POISON_BYTE, n); }
#else
#define json_poison(p, n) ((void)0)
#endif

void json_free(json_t *node) {
    if (!node) return;
    switch (node->type) {
        case JSON_STRING:
            json_poison(node->str_val, node->str_len ? node->str_len : (node->str_val ? strlen(node->str_val) : 0));
            free(node->str_val); break;
        case JSON_ARRAY:
            for (size_t i = 0; i < node->c.count; i++) json_free(node->c.items[i]);
            free(node->c.items);
            break;
        case JSON_OBJECT:
            for (size_t i = 0; i < node->c.count; i++) {
                json_poison(node->c.keys[i], node->c.keys[i] ? strlen(node->c.keys[i]) : 0);
                free(node->c.keys[i]);
                json_free(node->c.items[i]);
            }
            free(node->c.keys);
            free(node->c.items);
            break;
        default: break;
    }
    free(node);
}

/* ================================================================
 *  JSON Schema Validation
 * ================================================================ */

/* Set error message, returning false */
static bool schema_fail(char **error_out, const char *fmt, const char *arg) {
    if (error_out) {
        size_t sz = strlen(fmt) + (arg ? strlen(arg) : 0) + 1;
        *error_out = (char *)malloc(sz);
        if (*error_out) snprintf(*error_out, sz, fmt, arg ? arg : "");
    }
    return false;
}

/* Recursive schema validation */
static bool json_validate_schema_inner(const json_t *schema, const json_t *value,
                                        const char *path, char **error_out) {
    if (!schema || schema->type != JSON_OBJECT) return true; /* no schema = valid */
    if (!value) return true; /* null value = valid (optional field) */

    /* Get expected type */
    json_t *type_node = json_obj_get(schema, "type");
    const char *type_str = (type_node && type_node->type == JSON_STRING) ? type_node->str_val : NULL;

    /* Type validation */
    if (type_str) {
        bool type_ok = false;
        if (strcmp(type_str, "string") == 0)  type_ok = (value->type == JSON_STRING);
        else if (strcmp(type_str, "number") == 0) type_ok = (value->type == JSON_NUMBER);
        else if (strcmp(type_str, "integer") == 0) {
            type_ok = (value->type == JSON_NUMBER && value->num_val == (double)(int)value->num_val);
        }
        else if (strcmp(type_str, "boolean") == 0) type_ok = (value->type == JSON_BOOL);
        else if (strcmp(type_str, "array") == 0)   type_ok = (value->type == JSON_ARRAY);
        else if (strcmp(type_str, "object") == 0)  type_ok = (value->type == JSON_OBJECT);
        else if (strcmp(type_str, "null") == 0)    type_ok = (value->type == JSON_NULL);
        if (!type_ok) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: expected type '%s'", path ? path : "root", type_str);
            return schema_fail(error_out, "%s", buf);
        }
    }

    /* Enum validation */
    json_t *enum_node = json_obj_get(schema, "enum");
    if (enum_node && enum_node->type == JSON_ARRAY && enum_node->c.count > 0) {
        bool found = false;
        for (size_t i = 0; i < enum_node->c.count; i++) {
            /* Compare serialized forms */
            char *v_str = json_serialize(value);
            char *e_str = json_serialize(enum_node->c.items[i]);
            if (v_str && e_str && strcmp(v_str, e_str) == 0) found = true;
            free(v_str);
            free(e_str);
            if (found) break;
        }
        if (!found) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: value not in enum", path ? path : "root");
            return schema_fail(error_out, "%s", buf);
        }
    }

    /* String constraints */
    if (value->type == JSON_STRING) {
        size_t len = strlen(value->str_val);
        json_t *min_v = json_obj_get(schema, "minLength");
        if (min_v && min_v->type == JSON_NUMBER && len < (size_t)min_v->num_val) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: string too short (min %d)",
                     path ? path : "root", (int)min_v->num_val);
            return schema_fail(error_out, "%s", buf);
        }
        json_t *max_v = json_obj_get(schema, "maxLength");
        if (max_v && max_v->type == JSON_NUMBER && len > (size_t)max_v->num_val) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: string too long (max %d)",
                     path ? path : "root", (int)max_v->num_val);
            return schema_fail(error_out, "%s", buf);
        }
    }

    /* Number constraints */
    if (value->type == JSON_NUMBER) {
        json_t *min_v = json_obj_get(schema, "minimum");
        if (min_v && min_v->type == JSON_NUMBER && value->num_val < min_v->num_val) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: below minimum (%.0f)",
                     path ? path : "root", min_v->num_val);
            return schema_fail(error_out, "%s", buf);
        }
        json_t *max_v = json_obj_get(schema, "maximum");
        if (max_v && max_v->type == JSON_NUMBER && value->num_val > max_v->num_val) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: above maximum (%.0f)",
                     path ? path : "root", max_v->num_val);
            return schema_fail(error_out, "%s", buf);
        }
    }

    /* Array constraints */
    if (value->type == JSON_ARRAY) {
        json_t *min_v = json_obj_get(schema, "minItems");
        if (min_v && min_v->type == JSON_NUMBER && value->c.count < (size_t)min_v->num_val) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: too few items (min %d)",
                     path ? path : "root", (int)min_v->num_val);
            return schema_fail(error_out, "%s", buf);
        }
        json_t *max_v = json_obj_get(schema, "maxItems");
        if (max_v && max_v->type == JSON_NUMBER && value->c.count > (size_t)max_v->num_val) {
            char buf[128];
            snprintf(buf, sizeof(buf), "[schema] at %s: too many items (max %d)",
                     path ? path : "root", (int)max_v->num_val);
            return schema_fail(error_out, "%s", buf);
        }

        /* Items schema for each element */
        json_t *items_schema = json_obj_get(schema, "items");
        if (items_schema) {
            char child_path[256];
            for (size_t i = 0; i < value->c.count; i++) {
                snprintf(child_path, sizeof(child_path), "%s/%zu", path ? path : "root", i);
                if (!json_validate_schema_inner(items_schema, value->c.items[i], child_path, error_out))
                    return false;
            }
        }
    }

    /* Object properties */
    if (value->type == JSON_OBJECT) {
        /* Required properties */
        json_t *required = json_obj_get(schema, "required");
        if (required && required->type == JSON_ARRAY) {
            for (size_t i = 0; i < required->c.count; i++) {
                if (required->c.items[i]->type != JSON_STRING) continue;
                if (!json_has(value, required->c.items[i]->str_val)) {
                    char buf[256];
                    snprintf(buf, sizeof(buf), "[schema] at %s: missing required property '%s'",
                             path ? path : "root", required->c.items[i]->str_val);
                    return schema_fail(error_out, "%s", buf);
                }
            }
        }

        /* Property schemas */
        json_t *properties = json_obj_get(schema, "properties");
        if (properties && properties->type == JSON_OBJECT) {
            char child_path[256];
            for (size_t i = 0; i < properties->c.count; i++) {
                const char *key = properties->c.keys[i];
                json_t *prop_schema = properties->c.items[i];
                json_t *prop_val = json_obj_get(value, key);
                if (prop_val) {
                    snprintf(child_path, sizeof(child_path), "%s/%s", path ? path : "root", key);
                    if (!json_validate_schema_inner(prop_schema, prop_val, child_path, error_out))
                        return false;
                }
            }
        }
    }

    return true;
}

bool json_validate_schema(const json_t *schema, const json_t *value, char **error_out) {
    if (error_out) *error_out = NULL;
    return json_validate_schema_inner(schema, value, NULL, error_out);
}
