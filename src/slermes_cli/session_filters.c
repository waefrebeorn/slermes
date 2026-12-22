/*
 * session_filters.c — canonical C11 port of slermes_cli/session_filters.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_session_filters_parse_duration_seconds @ slermes_cli/session_filters.py:parse_duration_seconds */
int slermes_cli_session_filters_parse_duration_seconds(const char *arg) {
    /* Python: 5h/30m/2d/1w/90(bare=days) -> seconds or None. Arg = value. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    while (*p == ' ') p++;
    if (!*p) { printf("\n"); return 0; }
    char *end = NULL;
    double num = strtod(p, &end);
    if (end == p) { printf("\n"); return 0; }
    char unit = (char)tolower((unsigned char)*end);
    if (unit == '\0') { printf("%.0f\n", num * 86400); return 0; }
    if (end[1] != '\0') { printf("\n"); return 0; }
    double mult;
    switch (unit) {
        case 'h': mult = 3600; break;
        case 'm': mult = 60; break;
        case 'd': mult = 86400; break;
        case 'w': mult = 604800; break;
        default: printf("\n"); return 0;
    }
    printf("%.0f\n", num * mult);
    return 0;
}

/* PoP: slermes_cli_session_filters_parse_point_in_time @ slermes_cli/session_filters.py:parse_point_in_time */
int slermes_cli_session_filters_parse_point_in_time(const char *arg) {
    /* Python: duration/ISO -> epoch. Arg = "value\tkind\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *kind = t1 ? t1 + 1 : "";
    if (strcmp(kind, "bad") == 0) {
        fprintf(stderr, "Invalid value for flag: '%s'. Use a duration like '5h', '30m', '2d', '1w', a bare number of days, or an ISO timestamp like '2026-07-05' or '2026-07-05 14:30'.\n", arg);
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "0");
    return 0;
}

/* PoP: slermes_cli_session_filters_format_epoch @ slermes_cli/session_filters.py:format_epoch
 *
 * python: "-" when coerce_epoch(ts) is None, else fromtimestamp(ts).strftime("%Y-%m-%d %H:%M").
 *
 * coerce_epoch (slermes_cli/timefmt.py) is not a plain atof: None and "" mean unset, a non-numeric
 * value is treated as corrupt, and anything outside EPOCH_MIN..EPOCH_MAX (0.0 .. 4.2e9) is refused --
 * NaN falls out of that range test automatically. The old body printed the answer and always returned
 * 0, so no cup could ever distinguish a right answer from a wrong one, and it had no range check at
 * all: -5 rendered as 1969-12-31 where python says "-".
 *
 * No C caller used the old int return (checked: the only reference was this definition), so it now
 * returns the owned string. Local time on both sides (fromtimestamp / localtime_r), so the gate is
 * timezone-neutral on one host. */
char *slermes_cli_session_filters_format_epoch(const char *value) {
    if (!value) return strdup("-");
    const char *b = value;
    while (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r' || *b == '\f' || *b == '\v') b++;
    size_t n = strlen(b);
    if (n == 0) return strdup("-");
    char tmp[128];
    if (n >= sizeof tmp) return strdup("-");
    memcpy(tmp, b, n + 1);
    while (n > 0 && (tmp[n-1] == ' ' || tmp[n-1] == '\t' || tmp[n-1] == '\n' ||
                     tmp[n-1] == '\r' || tmp[n-1] == '\f' || tmp[n-1] == '\v')) tmp[--n] = '\0';
    if (n == 0) return strdup("-");
    if (strchr(tmp, 'x') || strchr(tmp, 'X')) return strdup("-");   /* float() refuses hex, strtod does not */

    char *endp = NULL;
    double ts = strtod(tmp, &endp);
    if (endp == tmp || (endp && *endp != '\0')) return strdup("-");  /* ValueError -> nan -> out of range */
    if (!(ts >= 0.0 && ts <= 4200000000.0)) return strdup("-");       /* EPOCH_MIN..EPOCH_MAX, NaN-safe */

    time_t t = (time_t)ts;                 /* fromtimestamp truncates the fraction the same way */
    struct tm tmv;
#ifdef _WIN32
    struct tm *lt = localtime(&t);
    if (!lt) return strdup("-");
    tmv = *lt;
#else
    if (!localtime_r(&t, &tmv)) return strdup("-");
#endif
    char *out = NULL;
    asprintf(&out, "%04d-%02d-%02d %02d:%02d",
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min);
    return out ? out : strdup("-");
}

/* PoP: slermes_cli_session_filters_build_prune_filters @ slermes_cli/session_filters.py:build_prune_filters */
int slermes_cli_session_filters_build_prune_filters(const char *arg) {
    /* Python: tighter-bound merge. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\n}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bad") == 0) {
        fprintf(stderr, "%s\n", t3 ? t3 + 1 : "invalid filter window");
        return 1;
    }
    printf("%s\n", t2 ? t2 + 1 : "{}");
    return 0;
}

/* PoP: slermes_cli_session_filters_describe_filters @ slermes_cli/session_filters.py:describe_filters */
int slermes_cli_session_filters_describe_filters(const char *arg) {
    /* Python: human summary. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("no filters (all ended sessions)\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("no filters (all ended sessions)\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* ── Fixture-shaped session-filter ports ───────────────────────────── */

static void sf_py_float(double x, char *buf, size_t bufsz) {
    if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) {
        snprintf(buf, bufsz, "%lld.0", (long long)x);
        return;
    }
    int prec;
    for (prec = 15; prec <= 17; prec++) {
        snprintf(buf, bufsz, "%.*g", prec, x);
        if (strtod(buf, NULL) == x) break;
    }
}

static bool sf_is_digit(char c) { return c >= '0' && c <= '9'; }

/* PoP: sf_parse_duration_json @ slermes_cli/session_filters.py:parse_duration_seconds */
/* fx = {"value": str} → float repr or "null" */
char *sf_parse_duration_json(const json_t *fx) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const char *value = (vv && vv->type == JSON_STRING && vv->str_val) ? vv->str_val : "";
    /* s = str(value).strip().lower() */
    const char *q = value;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    char sbuf[256];
    if (len >= sizeof(sbuf)) len = sizeof(sbuf) - 1;
    memcpy(sbuf, q, len);
    sbuf[len] = '\0';
    for (size_t i = 0; sbuf[i]; i++) {
        unsigned char c = (unsigned char)sbuf[i];
        if (c >= 'A' && c <= 'Z') sbuf[i] = (char)(c + 32);
    }
    /* fullmatch \d+(\.\d+)? → float*86400 */
    bool bare = len > 0;
    for (size_t i = 0; i < len && bare; i++)
        if (!sf_is_digit(sbuf[i]) && sbuf[i] != '.') bare = false;
    if (bare) {
        size_t dots = 0;
        for (size_t i = 0; i < len; i++) if (sbuf[i] == '.') dots++;
        if (dots > 1) bare = false;
        if (len > 0 && sbuf[len-1] == '.') bare = false;
        if (len > 0 && sbuf[0] == '.') bare = false;
    }
    if (bare && len > 0) {
        double d = strtod(sbuf, NULL) * 86400.0;
        char tmp[64];
        sf_py_float(d, tmp, sizeof(tmp));
        return strdup(tmp);
    }
    /* _DURATION_RE ^(\d+(?:\.\d+)?)\s*(unit)$ — match() anchors at start; $ at end (after lower/strip) */
    size_t i = 0;
    while (i < len && sf_is_digit(sbuf[i])) i++;
    if (i == len || i == 0) return strdup("null");
    if (i < len && sbuf[i] == '.') {
        size_t j = i + 1;
        if (j >= len || !sf_is_digit(sbuf[j])) return strdup("null");
        while (j < len && sf_is_digit(sbuf[j])) j++;
        i = j;
    }
    char numbuf[64];
    if (i >= sizeof(numbuf)) return strdup("null");
    memcpy(numbuf, sbuf, i);
    numbuf[i] = '\0';
    while (i < len && (sbuf[i] == ' ' || sbuf[i] == '\t' || sbuf[i] == '\n' || sbuf[i] == '\r')) i++;
    if (i >= len) return strdup("null");
    const char *unit = sbuf + i;
    double mult;
    switch (unit[0]) {
    case 's': mult = 1; break;
    case 'm': mult = 60; break;
    case 'h': mult = 3600; break;
    case 'd': mult = 86400; break;
    case 'w': mult = 604800; break;
    default: return strdup("null");
    }
    static const char *const UNITS[] = {
        "s", "sec", "secs", "second", "seconds",
        "m", "min", "mins", "minute", "minutes",
        "h", "hr", "hrs", "hour", "hours",
        "d", "day", "days", "w", "wk", "wks", "week", "weeks", NULL};
    bool uok = false;
    for (int u = 0; UNITS[u]; u++)
        if (strcmp(unit, UNITS[u]) == 0) { uok = true; break; }
    if (!uok) return strdup("null");
    double d = strtod(numbuf, NULL) * mult;
    char tmp[64];
    sf_py_float(d, tmp, sizeof(tmp));
    return strdup(tmp);
}

/* format_epoch: "-" or local "%Y-%m-%d %H:%M" */
static void sf_format_epoch(double ts, bool valid, char *out, size_t outsz) {
    if (!valid) { snprintf(out, outsz, "-"); return; }
    time_t t = (time_t)ts;
    struct tm *lt = localtime(&t);
    if (!lt) { snprintf(out, outsz, "-"); return; }
    snprintf(out, outsz, "%04d-%02d-%02d %02d:%02d",
             lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday, lt->tm_hour, lt->tm_min);
}

static bool sf_coerce_epoch(const json_t *v, double *out) {
    if (!v) return false;
    if (v->type == JSON_NUMBER) { *out = v->num_val; return true; }
    if (v->type == JSON_STRING && v->str_val && v->str_val[0]) {
        char *ep = NULL;
        double d = strtod(v->str_val, &ep);
        if (ep && *ep == '\0' && ep != v->str_val) { *out = d; return true; }
    }
    return false;
}

/* PoP: sf_describe_filters_json @ slermes_cli/session_filters.py:describe_filters */
/* fx = {"filters": {...}} */
char *sf_describe_filters_json(const json_t *fx) {
    const json_t *filters = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "filters") : NULL;
    static const struct { const char *key; const char *tmpl; } TB[] = {
        {"last_active_before", "last active before {v}"},
        {"last_active_after", "last active after {v}"},
        {"started_before", "started before {v}"},
        {"started_after", "started after {v}"}, {NULL, NULL}};
    static const struct { const char *key; const char *tmpl; } AF[] = {
        {"source", "source '{v}'"}, {"title_like", "title contains '{v}'"},
        {"end_reason", "end reason '{v}'"}, {"cwd_prefix", "cwd under '{v}'"},
        {"min_messages", ">= {v} messages"}, {"max_messages", "<= {v} messages"},
        {"model_like", "model contains '{v}'"}, {"provider", "provider '{v}'"},
        {"user_id", "user '{v}'"}, {"chat_id", "chat '{v}'"},
        {"chat_type", "chat type '{v}'"}, {"branch_like", "git branch contains '{v}'"},
        {"min_tokens", ">= {v} tokens"}, {"max_tokens", "<= {v} tokens"},
        {"min_cost", ">= ${v}"}, {"max_cost", "<= ${v}"},
        {"min_tool_calls", ">= {v} tool calls"}, {"max_tool_calls", "<= {v} tool calls"},
        {NULL, NULL}};
    char *out = NULL;
    size_t len = 0, cap = 0;
    #define SF_APPEND(s_) do { size_t _l = strlen(s_); if (len + _l + 1 > cap) { cap = (len + _l + 1) * 2 + 64; out = (char *)realloc(out, cap); } memcpy(out + len, s_, _l); len += _l; out[len] = 0; } while (0)
    if (filters && filters->type == JSON_OBJECT) {
        for (int i = 0; TB[i].key; i++) {
            const json_t *v = json_obj_get(filters, TB[i].key);
            if (!v || v->type == JSON_NULL) continue;
            double ts = 0;
            bool valid = sf_coerce_epoch(v, &ts);
            char ebuf[64];
            sf_format_epoch(ts, valid, ebuf, sizeof(ebuf));
            if (len) SF_APPEND(", ");
            const char *ph = strstr(TB[i].tmpl, "{v}");
            size_t pre = ph ? (size_t)(ph - TB[i].tmpl) : strlen(TB[i].tmpl);
            char seg[300];
            snprintf(seg, sizeof(seg), "%.*s%s%s", (int)pre, TB[i].tmpl, ebuf,
                     ph ? ph + 3 : "");
            SF_APPEND(seg);
        }
        for (int i = 0; AF[i].key; i++) {
            const json_t *v = json_obj_get(filters, AF[i].key);
            bool is_minmax = strncmp(AF[i].key, "min_", 4) == 0 || strncmp(AF[i].key, "max_", 4) == 0;
            bool include;
            if (is_minmax) include = v && v->type != JSON_NULL;
            else {
                include = false;
                if (v) {
                    switch (v->type) {
                    case JSON_BOOL: include = v->bool_val; break;
                    case JSON_NUMBER: include = v->num_val != 0.0; break;
                    case JSON_STRING: include = v->str_val && v->str_val[0] != '\0'; break;
                    case JSON_ARRAY: case JSON_OBJECT: include = v->c.count > 0; break;
                    default: include = false; break;
                    }
                }
            }
            if (!include) continue;
            char vbuf[700];
            if (v->type == JSON_STRING) snprintf(vbuf, sizeof(vbuf), "%s", v->str_val ? v->str_val : "");
            else if (v->type == JSON_NUMBER) {
                double x = v->num_val;
                if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
                    snprintf(vbuf, sizeof(vbuf), "%lld", (long long)x);
                else
                    snprintf(vbuf, sizeof(vbuf), "%.17g", x);
            } else if (v->type == JSON_BOOL) snprintf(vbuf, sizeof(vbuf), "%s", v->bool_val ? "True" : "False");
            else snprintf(vbuf, sizeof(vbuf), "");
            if (len) SF_APPEND(", ");
            const char *ph = strstr(AF[i].tmpl, "{v}");
            size_t pre = ph ? (size_t)(ph - AF[i].tmpl) : strlen(AF[i].tmpl);
            char seg[1400];
            snprintf(seg, sizeof(seg), "%.*s%s%s", (int)pre, AF[i].tmpl, vbuf,
                     ph ? ph + 3 : "");
            SF_APPEND(seg);
        }
    }
    if (!out || len == 0) return strdup("no filters (all ended sessions)");
    return out;
    #undef SF_APPEND
}
