/* scheduler_turn_verdict.c — port of cron/scheduler_turn_verdict.py.
 *
 * The module exists to stop two opposite lies in cron receipts:
 *   - a run whose first line is EXACTLY "[CRON_FAILURE]" failed even if the tail reads cheerful,
 *   - a run in which every tool call was refused before it ran did no work, even though the agent produced a
 *     perfectly fluent answer.
 * Both predicates are pure; the only side effect in the reference is an INFO log on the refusal path.
 */
#include "scheduler_turn_verdict.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Python str.splitlines(): \n, \r, \r\n, \v, \f, \x1c \x1d \x1e, \x85, \u2028, \u2029 all end a line. The UTF-8
 * forms are matched BEFORE the ASCII pass so a multibyte separator is not seen as two bytes of text. */
static int stv_break_len(const char *p) {
    unsigned char c = (unsigned char)p[0];
    if (c == '\n') return 1;
    if (c == '\r') return (p[1] == '\n') ? 2 : 1;
    if (c == '\v' || c == '\f' || c == 0x1c || c == 0x1d || c == 0x1e) return 1;
    if (c == 0xC2 && (unsigned char)p[1] == 0x85) return 2;              /* U+0085 NEL */
    if (c == 0xE2 && (unsigned char)p[1] == 0x80 && (unsigned char)p[2] == 0xA8) return 3;  /* U+2028 */
    if (c == 0xE2 && (unsigned char)p[1] == 0x80 && (unsigned char)p[2] == 0xA9) return 3;  /* U+2029 */
    return 0;
}

/* A line is [start,end) in the source; the python side keeps the text WITHOUT its terminator. */
static int stv_next_line(const char *s, size_t len, size_t pos, size_t *start, size_t *end) {
    if (pos >= len) return 0;
    size_t i = pos;
    while (i < len) {
        int b = stv_break_len(s + i);
        if (b) { *start = pos; *end = i; return 1; }
        i++;
    }
    *start = pos; *end = len;
    return 1;
}

static size_t stv_rstrip(const char *s, size_t n) {
    while (n > 0) {
        unsigned char c = (unsigned char)s[n - 1];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f') { n--; continue; }
        break;
    }
    return n;
}

static size_t stv_lstrip(const char *s, size_t n) {
    size_t i = 0;
    while (i < n) {
        unsigned char c = (unsigned char)s[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f') { i++; continue; }
        break;
    }
    return i;
}

char *stv_cron_failure_marker_error(const char *text) {
    const char *s = text ? text : "";
    size_t len = strlen(s), start = 0, end = 0;
    /* `lines = (text or "").splitlines()` -- an empty string has NO lines. */
    if (!stv_next_line(s, len, 0, &start, &end)) return NULL;
    size_t first_len = stv_rstrip(s + start, end - start);
    if (first_len != strlen(STV_FAILURE_MARKER) ||
        strncmp(s + start, STV_FAILURE_MARKER, first_len) != 0)
        return NULL;                                    /* not the exact standalone first line */
    /* evidence = "\n".join(lines[1:]).strip() */
    size_t out_cap = len + 1, out_n = 0, pos = end;
    int b = stv_break_len(s + end);
    pos = end + (size_t)(b > 0 ? b : 0);
    char *out = (char *)malloc(out_cap);
    if (!out) return NULL;
    int first = 1;
    while (stv_next_line(s, len, pos, &start, &end)) {
        if (!first) out[out_n++] = '\n';
        memcpy(out + out_n, s + start, end - start);
        out_n += end - start;
        first = 0;
        int nb = stv_break_len(s + end);
        if (!nb) break;                                 /* last line, no terminator */
        pos = end + (size_t)nb;
    }
    size_t lead = stv_lstrip(out, out_n);
    size_t trimmed = stv_rstrip(out + lead, out_n - lead);
    if (trimmed == 0) {
        free(out);
        char *d = (char *)malloc(sizeof(STV_DEFAULT_ERROR));
        if (d) memcpy(d, STV_DEFAULT_ERROR, sizeof(STV_DEFAULT_ERROR));
        return d;
    }
    char *res = (char *)malloc(trimmed + 1);
    if (!res) { free(out); return NULL; }
    memcpy(res, out + lead, trimmed);
    res[trimmed] = '\0';
    free(out);
    return res;
}

/* Python `refused != attempted` -- bool is an int, int and float compare numerically, strings by value, and any
 * other pairing is unequal. None on the left is caught by the caller's `attempted is None` guard. */
static double stv_num(const json_t *v) {
    if (!v) return 0.0;
    if (v->type == JSON_BOOL) return v->bool_val ? 1.0 : 0.0;
    return v->num_val;
}

static int stv_is_numlike(const json_t *v) {
    return v && (v->type == JSON_NUMBER || v->type == JSON_BOOL);
}

static int stv_values_equal(const json_t *a, const json_t *b) {
    if (!a || !b) return (!a && !b);
    if (stv_is_numlike(a) && stv_is_numlike(b)) return stv_num(a) == stv_num(b);
    if (a->type == JSON_STRING && b->type == JSON_STRING)
        return a->str_val && b->str_val && strcmp(a->str_val, b->str_val) == 0;
    if (a->type == JSON_NULL && b->type == JSON_NULL) return 1;
    return 0;
}

char *stv_refused_turn_error(const json_t *result, const char *final_response, const char **raise_type) {
    if (raise_type) *raise_type = NULL;
    char *marker = stv_cron_failure_marker_error(final_response);
    if (marker) { free(marker); return NULL; }          /* the marker already spoke */
    const json_t *attempted = result ? json_obj_get(result, "tool_calls_attempted") : NULL;
    const json_t *refused = result ? json_obj_get(result, "tool_calls_refused") : NULL;
    if (!attempted || attempted->type == JSON_NULL) return NULL;
    if (!stv_is_numlike(attempted)) {                   /* `attempted <= 0` on a str raises TypeError */
        if (raise_type) *raise_type = "TypeError";
        return NULL;
    }
    if (stv_num(attempted) <= 0.0) return NULL;
    if (!stv_values_equal(refused, attempted)) return NULL;
    /* logging.getLogger(__name__).info(...) -- the reference logs the refused names; the verdict is the contract. */
    fprintf(stderr, "INFO cron turn refused tools: %s\n", "[]");
    char *d = (char *)malloc(sizeof(STV_REFUSED_ERROR));
    if (d) memcpy(d, STV_REFUSED_ERROR, sizeof(STV_REFUSED_ERROR));
    return d;
}
