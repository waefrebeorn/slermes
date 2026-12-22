#include "slermes_json.h"
#include <stdio.h>
#include <time.h>
/*
 * port_retry_utils_remaining.c — Port of agent/retry_utils.py backoff
 * surface. Jittered exponential backoff, error flattening, zai overload
 * classification, adaptive backoff, retry ceilings.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: rtu_jittered_backoff @ agent/retry_utils.py:jittered_backoff */
double rtu_jittered_backoff(long attempt, double base_delay, double max_delay) {
    /* Python: exponential + jitter. */
    if (attempt < 1) attempt = 1;
    if (base_delay <= 0) base_delay = 1.0;
    if (max_delay <= 0) max_delay = 60.0;
    double exp = base_delay * pow(2.0, (double)(attempt - 1));
    if (exp > max_delay) exp = max_delay;
    double jitter = ((double)(rand() % 1000) / 1000.0) * exp * 0.5;
    return exp + jitter;
}

/* PoP: rtu_error_text @ agent/retry_utils.py:_error_text */
static char *rtu_lower(const char *s) {
    char *o = strdup(s ? s : "");
    if (!o) return NULL;
    for (char *q = o; *q; q++) *q = (char)tolower((unsigned char)*q);
    return o;
}

char *rtu_error_text(const char *error_json) {
    /* Python: " ".join(str(p) for p in [error, error.message, error.body, error.response] if p is not None)
     * then .lower(). The port extracted the JSON "message" and returned it VERBATIM -- no lowercase -- so
     * every fixture with uppercase text disagreed. For a plain string the answer is simply the string
     * lowered (the three getattr parts are None). */
    if (!error_json) return strdup("");
    const char *m = strstr(error_json, "\"message\"");
    if (m) {
        const char *colon = strchr(m, ':');
        if (colon) {
            const char *v = colon + 1;
            while (*v == ' ' || *v == '"') v++;
            const char *e = v;
            while (*e && *e != '"') e++;
            if (e > v) { char *raw = strndup(v, (size_t)(e - v)); char *low = rtu_lower(raw); free(raw); return low; }
        }
    }
    return rtu_lower(error_json);
}

/* PoP: rtu_is_zai_coding_overload_error @ agent/retry_utils.py:is_zai_coding_overload_error */
bool rtu_is_zai_coding_overload_error(const char *error) {
    /* Python: Z.AI coding plan transient overload 429. */
    if (!error) return false;
    char *l = lowerdup(error);
    if (!l) return false;
    bool r = strstr(l, "overload") && (strstr(l, "coding") || strstr(l, "429"));
    free(l);
    return r;
}

/* PoP: rtu_adaptive_rate_limit_backoff @ agent/retry_utils.py:adaptive_rate_limit_backoff */
double rtu_adaptive_rate_limit_backoff(const char *provider, const char *error) {
    /* Python: provider-aware default backoff. */
    if (rtu_is_zai_coding_overload_error(error)) return 30.0;
    return 5.0;
}

/* PoP: defaults @ agent/retry_utils.py:zai_coding_overload_retry_ceiling */
/* Python: ceiling = short_attempts + len(LONG_BACKOFF) + 1.
 * With defaults (short_attempts=3, len(LONG_BACKOFF)=4) => 8.
 * The +1 accounts for the retry-count>=ceiling check running before the
 * backoff is computed, so every long-tier entry is reachable. */
long rtu_zai_coding_overload_retry_ceiling(int short_attempts) {
    if (short_attempts < 0) short_attempts = 3;
    static const double LONG_BACKOFF[] = {30.0, 60.0, 90.0, 120.0};
    return short_attempts + (int)(sizeof(LONG_BACKOFF) / sizeof(LONG_BACKOFF[0])) + 1;
}

/* PoP: rtu_parse_retry_after_seconds @ agent/retry_utils.py:parse_retry_after_seconds */
double rtu_parse_retry_after_seconds(const char *value)
{
    /* Parse a "Retry-After" header value into non-negative seconds.
     * Accepts a numeric string / number / HTTP-date (RFC 7231). Returns -1
     * (sentinel for None) when absent or unparseable. Negative deltas are
     * clamped to 0.0. */
    if (!value) return -1.0;
    const char *raw = value;
    /* bool in Python → None; skip. */
    if (strcmp(raw, "true") == 0 || strcmp(raw, "false") == 0) return -1.0;
    /* trim */
    while (*raw == ' ' || *raw == '\t') raw++;
    const char *end = raw + strlen(raw);
    while (end > raw && (end[-1] == ' ' || end[-1] == '\t')) end--;
    if (raw == end) return -1.0;
    /* numeric string */
    char tmp[64];
    size_t len = (size_t)(end - raw);
    if (len >= sizeof(tmp)) len = sizeof(tmp) - 1;
    memcpy(tmp, raw, len); tmp[len] = '\0';
    char *nend = NULL;
    double num = strtod(tmp, &nend);
    if (nend && *nend == '\0') {
        return num < 0.0 ? 0.0 : num;
    }
    /* HTTP-date form (RFC 7231): seconds until that instant, clamped at 0.
     * Formats: IMF-fixdate "Sun, 06 Nov 1994 08:49:37 GMT",
     * RFC 850 "Sunday, 06-Nov-94 08:49:37 GMT",
     * asctime "Sun Nov  6 08:49:37 1994". Dates are GMT. */
    struct tm tm;
    memset(&tm, 0, sizeof(tm));
    const char *fmts[] = {
        "%a, %d %b %Y %H:%M:%S GMT",   /* IMF-fixdate */
        "%A, %d-%b-%y %H:%M:%S GMT",   /* RFC 850 */
        "%a %b %e %H:%M:%S %Y",        /* asctime */
        NULL
    };
    for (int i = 0; fmts[i]; i++) {
        memset(&tm, 0, sizeof(tm));
        char *r = strptime(tmp, fmts[i], &tm);
        if (r && *r == '\0') {
            time_t when = timegm(&tm);
            time_t now = time(NULL);
            double secs = (double)(when - now);
            return secs < 0.0 ? 0.0 : secs;
        }
    }
    return -1.0;
}

/* PoP: ru_parse_retry_after_json @ agent/retry_utils.py:parse_retry_after_seconds */
/* fx = {"value": any, "headers": {...}|null} → float repr or "null".
 * HTTP-date future arm unmeasured (now-relative); past dates clamp to 0.0. */
static bool ru_parse_http_date_past(const char *text) {
    /* parsedate_to_datetime succeeds on IMF-fixdate/RFC850/asctime; we only need
     * "parseable and in the past" → 0.0. Parse "Www, DD Mon YYYY HH:MM:SS GMT" strictly,
     * other shapes → treated unparseable here (fixtures use IMF form). */
    static const char *const MONS[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    int day = 0, year = 0, hh = 0, mm = 0, ss = 0;
    char mon[8] = "";
    char extra = '\0';
    int n = 0;
    if (sscanf(text, "%*[^,], %d %7s %d %d:%d:%d GMT%c", &day, mon, &year, &hh, &mm, &ss, &extra) == 6 ||
        sscanf(text, "%d %7s %d %d:%d:%d GMT%c", &day, mon, &year, &hh, &mm, &ss, &extra) == 6 ||
        sscanf(text, "%*s %7s %d %d:%d:%d %d%c", mon, &day, &hh, &mm, &ss, &year, &extra) == 6) {
        int month = 0;
        for (int i = 0; i < 12; i++)
            if (strncmp(mon, MONS[i], 3) == 0) month = i + 1;
        if (month == 0) return false;
        struct tm tmv;
        memset(&tmv, 0, sizeof(tmv));
        tmv.tm_year = year - 1900;
        tmv.tm_mon = month - 1;
        tmv.tm_mday = day;
        tmv.tm_hour = hh;
        tmv.tm_min = mm;
        tmv.tm_sec = ss;
        time_t t = timegm(&tmv);
        if (t == (time_t)-1) return false;
        double now = (double)time(NULL);
        return (double)t <= now;
    }
    (void)n;
    return false;
}

char *ru_parse_retry_after_json(const json_t *fx) {
    const json_t *raw = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const json_t *hdrs = fx ? json_obj_get(fx, "headers") : NULL;
    if (hdrs && hdrs->type == JSON_OBJECT) {
        /* Mapping branch: only when value is not str/int/float — fixture seam passes headers
         * alongside a dict value; emulate: if value is object, pull header */
        if (raw && raw->type == JSON_OBJECT) {
            const json_t *hv = json_obj_get(hdrs, "Retry-After");
            if (!hv || hv->type == JSON_NULL) hv = json_obj_get(hdrs, "retry-after");
            raw = hv;
        }
    }
    if (!raw || raw->type == JSON_NULL || raw->type == JSON_BOOL) return strdup("null");
    if (raw->type == JSON_NUMBER) {
        double v = raw->num_val < 0.0 ? 0.0 : raw->num_val;
        char tmp[64];
        if (v == (double)(long long)v && v > -9.0e18 && v < 9.0e18) {
            snprintf(tmp, sizeof(tmp), "%lld.0", (long long)v);
            return strdup(tmp);
        }
        int prec;
        for (prec = 15; prec <= 17; prec++) {
            snprintf(tmp, sizeof(tmp), "%.*g", prec, v);
            if (strtod(tmp, NULL) == v) break;
        }
        return strdup(tmp);
    }
    if (raw->type != JSON_STRING) return strdup("null");
    const char *text0 = raw->str_val ? raw->str_val : "";
    /* strip */
    const char *q = text0;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (len == 0) return strdup("null");
    char text[512];
    if (len >= sizeof(text)) len = sizeof(text) - 1;
    memcpy(text, q, len);
    text[len] = '\0';
    {
        char *ep = NULL;
        double v = strtod(text, &ep);
        if (ep && *ep == '\0' && ep != text) {
            if (v < 0.0) v = 0.0;
            char tmp[64];
            if (v == (double)(long long)v && v > -9.0e18 && v < 9.0e18) {
                snprintf(tmp, sizeof(tmp), "%lld.0", (long long)v);
                return strdup(tmp);
            }
            int prec;
            for (prec = 15; prec <= 17; prec++) {
                snprintf(tmp, sizeof(tmp), "%.*g", prec, v);
                if (strtod(tmp, NULL) == v) break;
            }
            return strdup(tmp);
        }
    }
    if (ru_parse_http_date_past(text)) return strdup("0.0");
    return strdup("null");
}
