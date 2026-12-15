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

/* Reference:
 *   text = ts_value.strip()
 *   _TIMESTAMP_PREFIX_RE match -> _parse_timestamp_match (human "[Tue 2026-04-28 13:40:53 CEST]" or bracketed ISO)
 *   else float(text)                       -> epoch (0 allowed, negatives allowed but ref format raises on Windows)
 *   else _parse_iso(text, tz): datetime.fromisoformat(text) | strptime("%Y-%m-%dT%H:%M:%S%z")
 *        naive dt (no offset)   -> dt.astimezone()  => interpret as LOCAL wall time
 *        aware dt (Z or ±HH:MM) -> exact offset
 *   anything else -> None.
 * The previous body used strtol (v > 0) so "0"/"1.5"/negatives were refused, and sscanf() on the ISO text
 * IGNORED the suffix entirely: a naive "2026-04-28T13:40:53" was treated as UTC instead of local, and
 * "+02:00" was dropped. */
long mts_coerce_message_timestamp(const char *value) {
    if (!value) return -1;
    char buf[256];
    snprintf(buf, sizeof buf, "%s", value);
    char *p = buf;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f' || *p == '\v') p++;
    size_t L = strlen(p);
    while (L > 0 && (p[L-1] == ' ' || p[L-1] == '\t' || p[L-1] == '\n' || p[L-1] == '\r' || p[L-1] == '\f' || p[L-1] == '\v')) p[--L] = '\0';
    if (!*p) return -1;
    /* numeric (float) */
    char *end = NULL;
    double dv = strtod(p, &end);
    if (end != p && *end == '\0') {
        if (dv < 0) return -1;          /* fromtimestamp raises on Windows -> "" */
        if (dv > 4102444800.0) return -1; /* 2100: outside platform localtime range */
        return (long)dv;
    }
    /* "[Tue 2026-04-28 13:40:53 CEST]" (human) or "[2026-04-13T17:02:06+0200]" (old ISO): the reference runs
     * _TIMESTAMP_PREFIX_RE first and parses the inner text. A human stamp is strptime'd WITHOUT its tz
     * name, so it is a LOCAL wall time (measured: "[Tue 2026-04-28 13:40:53 CEST]" formats back as
     * 13:40:53 Eastern Daylight Time, not as CEST). */
    if (*p == '[') {
        char inner[256];
        snprintf(inner, sizeof inner, "%s", p + 1);
        size_t il = strlen(inner);
        while (il > 0 && (inner[il-1] == ']' || inner[il-1] == ' ' || inner[il-1] == '\t')) inner[--il] = '\0';
        int y2 = 0, mo2 = 0, d2 = 0, h2 = 0, mi2 = 0, se2 = 0;
        char dow[8];
        if (sscanf(inner, "%3s %4d-%2d-%2d %2d:%2d:%2d", dow, &y2, &mo2, &d2, &h2, &mi2, &se2) == 7
            && strlen(dow) == 3 && dow[0] >= 'A' && dow[0] <= 'Z') {
            struct tm bt;
            memset(&bt, 0, sizeof bt);
            bt.tm_year = y2 - 1900; bt.tm_mon = mo2 - 1; bt.tm_mday = d2;
            bt.tm_hour = h2; bt.tm_min = mi2; bt.tm_sec = se2; bt.tm_isdst = -1;
            time_t btt = mktime(&bt);
            return (btt == (time_t)-1) ? -1 : (long)btt;
        }
        /* bracketed ISO -> parse the inner text as ISO */
        if (strchr(inner, 'T')) {
            int y3 = 0, mo3 = 0, d3 = 0, h3 = 0, mi3 = 0, se3 = 0, n3 = 0;
            if (sscanf(inner, "%4d-%2d-%2dT%2d:%2d:%2d%n", &y3, &mo3, &d3, &h3, &mi3, &se3, &n3) >= 6 && n3 > 0) {
                const char *r3 = inner + n3;
                int off3 = 0, aw3 = 0;
                if (*r3 == 'Z' || *r3 == 'z') { aw3 = 1; off3 = 0; }
                else if (*r3 == '+' || *r3 == '-') {
                    int sg = (*r3 == '+') ? 1 : -1, oh = 0, om = 0;
                    if (sscanf(r3 + 1, "%2d:%2d", &oh, &om) >= 1 || sscanf(r3 + 1, "%2d%2d", &oh, &om) >= 1)
                        { aw3 = 1; off3 = sg * (oh * 3600 + om * 60); }
                }
                struct tm t3;
                memset(&t3, 0, sizeof t3);
                t3.tm_year = y3 - 1900; t3.tm_mon = mo3 - 1; t3.tm_mday = d3;
                t3.tm_hour = h3; t3.tm_min = mi3; t3.tm_sec = se3;
                time_t tt3 = aw3 ? (timegm(&t3) - off3) : (t3.tm_isdst = -1, mktime(&t3));
                if (tt3 != (time_t)-1) return (long)tt3;
            }
        }
        return -1;
    }
    /* ISO-8601: YYYY-MM-DDTHH:MM[:SS[.frac]][Z|±HH[:MM]] */
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, se = 0;
    int n = 0;
    if (sscanf(p, "%4d-%2d-%2dT%2d:%2d:%2d%n", &y, &mo, &d, &h, &mi, &se, &n) >= 6 && n > 0) {
        const char *r = p + n;
        /* fractional seconds */
        if (*r == '.') { r++; while (*r >= '0' && *r <= '9') r++; }
        int offset = 0, aware = 0;
        if (*r == 'Z' || *r == 'z') { aware = 1; offset = 0; r++; }
        else if (*r == '+' || *r == '-') {
            int sign = (*r == '+') ? 1 : -1;
            int oh = 0, om = 0;
            if (sscanf(r + 1, "%2d:%2d", &oh, &om) >= 1 || sscanf(r + 1, "%2d%2d", &oh, &om) >= 1) {
                aware = 1; offset = sign * (oh * 3600 + om * 60);
            }
        }
        struct tm t;
        memset(&t, 0, sizeof t);
        t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d;
        t.tm_hour = h; t.tm_min = mi; t.tm_sec = se;
        time_t tt;
        if (aware) { tt = timegm(&t) - offset; }
        else { t.tm_isdst = -1; tt = mktime(&t); }
        if (tt != (time_t)-1) return (long)tt;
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
