/*
 * port_message_timestamps_remaining.c — Port of gateway/message_timestamps.py
 * timestamp surface. Coercion, formatting, prefix stripping, prefix
 * parsing.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: mts_coerce_message_timestamp @ gateway/message_timestamps.py:coerce_message_timestamp */
long mts_coerce_message_timestamp(const char *value) {
    /* Python: epoch number or iso parse; -1 on failure. */
    if (!value || !*value) return -1;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end != value && *end == '\0' && v > 0) return v;
    /* try iso: YYYY-MM-DD... */
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
    if (sscanf(value, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) >= 3) {
        struct tm t;
        memset(&t, 0, sizeof(t));
        t.tm_year = y - 1900;
        t.tm_mon = mo - 1;
        t.tm_mday = d;
        t.tm_hour = h;
        t.tm_min = mi;
        t.tm_sec = s;
        time_t tt = timegm(&t);
        if (tt > 0) return (long)tt;
    }
    return -1;
}

/* PoP: mts_format_message_timestamp @ gateway/message_timestamps.py:format_message_timestamp */
char *mts_format_message_timestamp(const char *value) {
    /* Python: [Tue 2026-04-28 13:40:53 CEST]. */
    long epoch = mts_coerce_message_timestamp(value);
    if (epoch < 0) return strdup("");
    time_t t = (time_t)epoch;
    struct tm lt;
    localtime_r(&t, &lt);
    char buf[128];
    strftime(buf, sizeof(buf), "[%a %Y-%m-%d %H:%M:%S %Z]", &lt);
    return strdup(buf);
}

/* PoP: mts_strip_leading_message_timestamps @ gateway/message_timestamps.py:strip_leading_message_timestamps */

/* The reference strips only prefixes that MATCH _TIMESTAMP_PREFIX_RE:
 *
 *   ^\[( (?P<dow>[A-Z][a-z]{2}) (?P<date>\d{4}-\d{2}-\d{2}) (?P<time>\d{2}:\d{2}:\d{2})
 *        (?: (?P<tz>[A-Za-z0-9_+\-/:]+))?  |  (?P<iso>\d{4}-\d{2}-\d{2}T[^\]]+) )\]\s*
 *
 * The previous body removed ANY "[...]" at the head of the message (and skipped leading whitespace before it),
 * so a user message beginning with a bracketed word -- "[urgent] call me" -- lost its word. Leading whitespace
 * is NOT skipped before a prefix in the reference either: the match is anchored at position 0.
 *
 * (The reference also returns the embedded epoch parsed from the matched stamp; this signature returns the
 * cleaned text, which is what the callers use.) */
static int mts_digit(char c) { return c >= '0' && c <= '9'; }

static int mts_is_dow(const char *p) {
    return p[0] >= 'A' && p[0] <= 'Z' && p[1] >= 'a' && p[1] <= 'z' && p[2] >= 'a' && p[2] <= 'z';
}

/* Returns the index just past the matched prefix (including the trailing \s*), or 0 for no match. */
static size_t mts_prefix_match(const char *p) {
    if (p[0] != '[') return 0;
    const char *q = p + 1;
    size_t m = 0;
    if (mts_is_dow(q) && q[3] == ' ' && mts_digit(q[4]) && mts_digit(q[5]) && mts_digit(q[6]) && mts_digit(q[7])
        && q[8] == '-' && mts_digit(q[9]) && mts_digit(q[10]) && q[11] == '-' && mts_digit(q[12])
        && mts_digit(q[13]) && q[14] == ' ') {
        const char *t = q + 15;
        if (mts_digit(t[0]) && mts_digit(t[1]) && t[2] == ':' && mts_digit(t[3]) && mts_digit(t[4])
            && t[5] == ':' && mts_digit(t[6]) && mts_digit(t[7])) {
            const char *r = t + 8;
            if (*r == ' ') {
                const char *z = r + 1;
                const char *zs = z;
                while (*z && *z != ']' && ((*z >= 'A' && *z <= 'Z') || (*z >= 'a' && *z <= 'z')
                       || mts_digit(*z) || *z == '_' || *z == '+' || *z == '-' || *z == '/' || *z == ':')) z++;
                if (*z == ']' && z > zs) { m = (size_t)(z - p) + 1; }
            }
            if (!m && *r == ']') { m = (size_t)(r - p) + 1; }
        }
    }
    if (!m) {
        /* iso form: 4-2-2 T ... until ']' */
        if (mts_digit(q[0]) && mts_digit(q[1]) && mts_digit(q[2]) && mts_digit(q[3]) && q[4] == '-'
            && mts_digit(q[5]) && mts_digit(q[6]) && q[7] == '-' && mts_digit(q[8]) && mts_digit(q[9])
            && q[10] == 'T') {
            const char *z = q + 11;
            while (*z && *z != ']') z++;
            if (*z == ']' && z > q + 11) m = (size_t)(z - p) + 1;
        }
    }
    if (!m) return 0;
    size_t i = m;
    while (p[i] == ' ' || p[i] == '\t' || p[i] == '\n' || p[i] == '\r' || p[i] == '\f' || p[i] == '\v') i++;
    return i;
}

char *mts_strip_leading_message_timestamps(const char *content) {
    if (!content) return strdup("");
    const char *p = content;
    for (;;) {
        size_t n = mts_prefix_match(p);
        if (!n) break;
        p += n;
    }
    return strdup(p);
}

/* PoP: mts_render_user_content_with_timestamp @ gateway/message_timestamps.py:render_user_content_with_timestamp */
char *mts_render_user_content_with_timestamp(const char *content, const char *timestamp) {
    /* Python: exactly one prefix. */
    if (!content) return strdup("");
    char *fmt = mts_format_message_timestamp(timestamp);
    char *out = NULL;
    asprintf(&out, "%s %s", fmt && *fmt ? fmt : "", content);
    free(fmt);
    return out;
}

/* PoP: mts_parse_timestamp_prefix @ gateway/message_timestamps.py:_parse_timestamp_prefix */
char *mts_parse_timestamp_prefix(const char *text) {
    /* Python: human or iso prefix match. */
    if (!text) return NULL;
    if (text[0] == '[') {
        const char *close = strchr(text, ']');
        if (close) return strndup(text + 1, (size_t)(close - text - 1));
    }
    int y, mo, d, h, mi, s;
    if (sscanf(text, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) >= 3) {
        const char *q = text;
        while (*q && *q != ' ') q++;
        return strndup(text, (size_t)(q - text));
    }
    return NULL;
}

/* PoP: mts_parse_timestamp_match @ gateway/message_timestamps.py:_parse_timestamp_match */
long mts_parse_timestamp_match(const char *match_text) {
    /* Python: match → epoch. */
    if (!match_text) return -1;
    return mts_coerce_message_timestamp(match_text);
}
