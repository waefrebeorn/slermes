#include "slermes_json.h"
#include <stdio.h>
/*
 * port_slermes_cli_timefmt.c — C11 port of slermes_cli/timefmt.py
 *
 * Small shared time-formatting helpers for CLI output.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include "port_slermes_cli_timefmt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* PoP: tf_relative_time @ slermes_cli/timefmt.py:relative_time */
char *tf_relative_time(double ts) {
    if (ts == 0) return strdup("?");
    double delta = (double)time(NULL) - ts;
    if (delta < 60) return strdup("just now");
    if (delta < 3600) {
        char *out = NULL;
        asprintf(&out, "%dm ago", (int)(delta / 60));
        return out;
    }
    if (delta < 86400) {
        char *out = NULL;
        asprintf(&out, "%dh ago", (int)(delta / 3600));
        return out;
    }
    if (delta < 172800) return strdup("yesterday");
    if (delta < 604800) {
        char *out = NULL;
        asprintf(&out, "%dd ago", (int)(delta / 86400));
        return out;
    }
    struct tm tm_info;
    localtime_r((time_t *)&ts, &tm_info);
    char *out = malloc(11);
    if (out) strftime(out, 11, "%Y-%m-%d", &tm_info);
    return out;
}

/* ── Fixture-shaped timefmt port (batch 37) ────────────────────────── */

/* PoP: tf37_relative_time_json @ slermes_cli/timefmt.py:relative_time */
/* fx = {"ts": any, "coerced": float|null, "now": float} */
char *tf37_relative_time_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "ts") : NULL;
    bool falsy = !tv || tv->type == JSON_NULL ||
                 (tv->type == JSON_NUMBER && tv->num_val == 0) ||
                 (tv->type == JSON_STRING && tv->str_val && !tv->str_val[0]) ||
                 (tv->type == JSON_BOOL && !tv->bool_val);
    const json_t *cv = fx ? json_obj_get(fx, "coerced") : NULL;
    if (falsy || !cv || cv->type != JSON_NUMBER) return strdup("?");
    double ts = cv->num_val;
    const json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
    double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
    double delta = now - ts;
    if (delta < 60) return strdup("just now");
    if (delta < 3600) { char *o = NULL; asprintf(&o, "%lldm ago", (long long)(delta / 60)); return o; }
    if (delta < 86400) { char *o = NULL; asprintf(&o, "%lldh ago", (long long)(delta / 3600)); return o; }
    if (delta < 172800) return strdup("yesterday");
    if (delta < 604800) { char *o = NULL; asprintf(&o, "%lldd ago", (long long)(delta / 86400)); return o; }
    {
        time_t tt = (time_t)ts;
        struct tm *lt = localtime(&tt);
        char *out = malloc(32);
        if (lt) strftime(out, 32, "%Y-%m-%d", lt);
        else snprintf(out, 32, "1970-01-01");
        return out;
    }
}
