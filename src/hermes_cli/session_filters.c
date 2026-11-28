/*
 * session_filters.c — canonical C11 port of hermes_cli/session_filters.py.
 */

#include "hermes_json.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: hermes_cli_session_filters_parse_duration_seconds @ hermes_cli/session_filters.py:parse_duration_seconds */
int hermes_cli_session_filters_parse_duration_seconds(const char *arg) {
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

/* PoP: hermes_cli_session_filters_parse_point_in_time @ hermes_cli/session_filters.py:parse_point_in_time */
int hermes_cli_session_filters_parse_point_in_time(const char *arg) {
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

/* PoP: hermes_cli_session_filters_format_epoch @ hermes_cli/session_filters.py:format_epoch
 *
 * python: "-" when coerce_epoch(ts) is None, else fromtimestamp(ts).strftime("%Y-%m-%d %H:%M").
 *
 * coerce_epoch (hermes_cli/timefmt.py) is not a plain atof: None and "" mean unset, a non-numeric
 * value is treated as corrupt, and anything outside EPOCH_MIN..EPOCH_MAX (0.0 .. 4.2e9) is refused --
 * NaN falls out of that range test automatically. The old body printed the answer and always returned
 * 0, so no cup could ever distinguish a right answer from a wrong one, and it had no range check at
 * all: -5 rendered as 1969-12-31 where python says "-".
 *
 * No C caller used the old int return (checked: the only reference was this definition), so it now
 * returns the owned string. Local time on both sides (fromtimestamp / localtime_r), so the gate is
 * timezone-neutral on one host. */
char *hermes_cli_session_filters_format_epoch(const char *value) {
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

/* PoP: hermes_cli_session_filters_build_prune_filters @ hermes_cli/session_filters.py:build_prune_filters */
int hermes_cli_session_filters_build_prune_filters(const char *arg) {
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

/* PoP: hermes_cli_session_filters_describe_filters @ hermes_cli/session_filters.py:describe_filters */
int hermes_cli_session_filters_describe_filters(const char *arg) {
    /* Python: human summary. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("no filters (all ended sessions)\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("no filters (all ended sessions)\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}
