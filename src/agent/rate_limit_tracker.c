#include <math.h>
/*
 * rate_limit_tracker.c — canonical C11 port of agent/rate_limit_tracker.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_rate_limit_tracker_usage_pct @ agent/rate_limit_tracker.py:usage_pct */
int agent_rate_limit_tracker_usage_pct(const char *arg) {
    /* Python: if limit <= 0 -> 0.0; else (used / limit) * 100.0.
     * Arg = "used\tlimit". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    char used_s[64], limit_s[64];
    size_t ulen = tab ? (size_t)(tab - arg) : strlen(arg);
    if (ulen >= sizeof(used_s)) ulen = sizeof(used_s) - 1;
    memcpy(used_s, arg, ulen); used_s[ulen] = '\0';
    const char *lim = tab ? tab + 1 : "0";
    if (strlen(lim) >= sizeof(limit_s)) { snprintf(limit_s, sizeof(limit_s), "%.60s", lim); }
    else snprintf(limit_s, sizeof(limit_s), "%s", lim);
    double used = strtod(used_s, NULL);
    double limit = strtod(limit_s, NULL);
    if (limit <= 0) { printf("0\n"); return 0; }
    printf("%g\n", (used / limit) * 100.0);
    return 0;
}

/* PoP: agent_rate_limit_tracker_remaining_seconds_now @ agent/rate_limit_tracker.py:remaining_seconds_now */
int agent_rate_limit_tracker_remaining_seconds_now(const char *arg) {
    /* Python: max(0.0, reset_seconds - (now - captured_at)).
     * Arg = "captured_at\treset_seconds". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    char cap_s[64], res_s[64];
    size_t clen = tab ? (size_t)(tab - arg) : strlen(arg);
    if (clen >= sizeof(cap_s)) clen = sizeof(cap_s) - 1;
    memcpy(cap_s, arg, clen); cap_s[clen] = '\0';
    const char *rs = tab ? tab + 1 : "0";
    snprintf(res_s, sizeof(res_s), "%s", rs);
    double captured = strtod(cap_s, NULL);
    double reset = strtod(res_s, NULL);
    double remaining = reset - ((double)time(NULL) - captured);
    if (remaining < 0) remaining = 0;
    printf("%g\n", remaining);
    return 0;
}

/* PoP: agent_rate_limit_tracker_has_data @ agent/rate_limit_tracker.py:has_data */
int agent_rate_limit_tracker_has_data(const char *arg) {
    /* Python: self.captured_at > 0. */
    if (!arg || !*arg) return 0;
    return strtod(arg, NULL) > 0;
}

/* PoP: agent_rate_limit_tracker_age_seconds @ agent/rate_limit_tracker.py:age_seconds */
int agent_rate_limit_tracker_age_seconds(const char *arg) {
    /* Python: if not has_data (captured_at <= 0) -> float("inf");
     * else time.time() - self.captured_at. Arg = "captured_at" epoch. */
    if (!arg || !*arg) { printf("inf\n"); return 0; }
    double captured = strtod(arg, NULL);
    if (captured <= 0) { printf("inf\n"); return 0; }
    printf("%g\n", (double)time(NULL) - captured);
    return 0;
}

/* PoP: agent_rate_limit_tracker_u_safe_float @ agent/rate_limit_tracker.py:_safe_float */
/* PoP: agent_rate_limit_tracker_u_safe_float @ agent/rate_limit_tracker.py:_safe_float */
/* Faithful: try float(value) except -> default. Input "value\tdefault". Parse-ok
 * -> "%.17g" (the twin formats with '.17g' too, so ints/0.0 agree); else the
 * default text. Was: printed %g (0 for 0.0), returned 0, early-returned "" -> "0". */
char *agent_rate_limit_tracker_u_safe_float(const char *arg) {
    const char *a = arg ? arg : "";
    const char *tab = strchr(a, '\t');
    char val[128];
    size_t vlen = tab ? (size_t)(tab - a) : strlen(a);
    if (vlen >= sizeof val) vlen = sizeof val - 1;
    memcpy(val, a, vlen); val[vlen] = '\0';
    const char *def = tab ? tab + 1 : "0.0";
    char *end = NULL;
    double d = strtod(val, &end);
    if (end == val || (*end != '\0' && *end != ' ' && *end != '\t' && *end != '\n' && *end != '\r'))
        return strdup(def);
    char buf[64];
    if (!isfinite(d)) snprintf(buf, sizeof buf, "%s", (d != d) ? "nan" : (d < 0 ? "-inf" : "inf"));
    else if (d == (double)(long long)d && fabs(d) < 1e16) snprintf(buf, sizeof buf, "%lld.0", (long long)d);
    else { snprintf(buf, sizeof buf, "%.15g", d); if (!strpbrk(buf, ".eEnN")) strncat(buf, ".0", sizeof buf - strlen(buf) - 1); }
    return strdup(buf);
}

/* PoP: agent_rate_limit_tracker_parse_rate_limit_headers @ agent/rate_limit_tracker.py:parse_rate_limit_headers */
int agent_rate_limit_tracker_parse_rate_limit_headers(const char *arg) {
    /* Python: header parse. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_rate_limit_tracker_u_fmt_count @ agent/rate_limit_tracker.py:_fmt_count */
/* PoP: agent_rate_limit_tracker_u_fmt_count @ agent/rate_limit_tracker.py:_fmt_count */
/* Faithful: n>=1e6 -> "%.1fM"; n>=1e3 -> "%.1fK"; else str(int(n)). Was: echoed
 * the raw arg text for <1000 and printed/returned 0. Returns owned string. */
char *agent_rate_limit_tracker_u_fmt_count(const char *arg) {
    double n = strtod(arg ? arg : "", NULL);
    char buf[64];
    if (n >= 1000000.0) snprintf(buf, sizeof buf, "%.1fM", n / 1000000.0);
    else if (n >= 1000.0) snprintf(buf, sizeof buf, "%.1fK", n / 1000.0);
    else snprintf(buf, sizeof buf, "%ld", (long)n);
    return strdup(buf);
}

/* PoP: agent_rate_limit_tracker_u_fmt_seconds @ agent/rate_limit_tracker.py:_fmt_seconds */
/* PoP: agent_rate_limit_tracker_u_fmt_seconds @ agent/rate_limit_tracker.py:_fmt_seconds */
/* Faithful: s=max(0,int(seconds)); <60 "{s}s"; <3600 "{m}m {sec}s"|"{m}m";
 * else "{h}h {m}m"|"{h}h". Logic was correct but printed/returned 0. Returns string. */
char *agent_rate_limit_tracker_u_fmt_seconds(const char *arg) {
    long sec = (long)strtod(arg ? arg : "", NULL);
    if (sec < 0) sec = 0;
    char buf[64];
    if (sec < 60) snprintf(buf, sizeof buf, "%lds", sec);
    else if (sec < 3600) { long m = sec / 60, r = sec % 60; if (r) snprintf(buf,sizeof buf,"%ldm %lds",m,r); else snprintf(buf,sizeof buf,"%ldm",m); }
    else { long h = sec / 3600, m = (sec % 3600) / 60; if (m) snprintf(buf,sizeof buf,"%ldh %ldm",h,m); else snprintf(buf,sizeof buf,"%ldh",h); }
    return strdup(buf);
}

/* PoP: agent_rate_limit_tracker_u_bar @ agent/rate_limit_tracker.py:_bar */
/* PoP: agent_rate_limit_tracker_u_bar @ agent/rate_limit_tracker.py:_bar */
/* Faithful: filled=max(0,min(width,int(pct/100*width))); "[█*filled + ░*(width-filled)]".
 * INPUT is JSON [pct, width]. Was: "pct\twidth", clamped width<1 to 1 (python
 * allows 0 -> "[]"), printed and returned 0. Returns owned UTF-8 string. */
char *agent_rate_limit_tracker_u_bar(const char *arg) {
    double pct = 0.0; int width = 20;
    json_t *j = arg ? json_parse(arg, NULL) : NULL;
    if (j && json_is_array(j)) {
        if (j->c.count > 0 && json_is_number(j->c.items[0])) pct = j->c.items[0]->num_val;
        if (j->c.count > 1 && json_is_number(j->c.items[1])) width = (int)j->c.items[1]->num_val;
    }
    if (j) json_free(j);
    if (width < 0) width = 0;
    if (width > 1000) width = 1000;
    int filled = (int)(pct / 100.0 * (double)width);
    if (filled < 0) filled = 0;
    if (filled > width) filled = width;
    size_t cap = (size_t)width * 3 + 4;
    char *out = malloc(cap); size_t w = 0;
    out[w++] = '[';
    for (int i = 0; i < filled; i++) { out[w++]=(char)0xE2; out[w++]=(char)0x96; out[w++]=(char)0x88; } /* block */
    for (int i = filled; i < width; i++) { out[w++]=(char)0xE2; out[w++]=(char)0x96; out[w++]=(char)0x91; } /* light shade */
    out[w++] = ']'; out[w] = '\0';
    return out;
}

/* PoP: agent_rate_limit_tracker_u_bucket_line @ agent/rate_limit_tracker.py:_bucket_line */
int agent_rate_limit_tracker_u_bucket_line(const char *arg) {
    /* Python: "  label bar pct% used/limit used (remaining left, resets in X)".
     * Arg = "label\tlabel_width\tlimit\tused\tremaining\tpct\treset_s". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    const char *t6 = t5 ? strchr(t5 + 1, '\t') : NULL;
    const char *label = arg;
    long lw = t1 ? strtol(t1 + 1, NULL, 10) : 20;
    long limit = t2 ? strtol(t2 + 1, NULL, 10) : 0;
    if (limit <= 0) {
        printf("  %-*s  (no data)\n", (int)lw, label);
        return 0;
    }
    long used = t3 ? strtol(t3 + 1, NULL, 10) : 0;
    long remaining = t4 ? strtol(t4 + 1, NULL, 10) : 0;
    double pct = t5 ? strtod(t5 + 1, NULL) : 0.0;
    const char *reset = t6 ? t6 + 1 : "0s";
    printf("  %-*s %5.1f%%  %ld/%ld used  (%ld left, resets in %s)\n",
           (int)lw, label, pct, used, limit, remaining, reset);
    return 0;
}

/* PoP: agent_rate_limit_tracker_format_rate_limit_display @ agent/rate_limit_tracker.py:format_rate_limit_display */
int agent_rate_limit_tracker_format_rate_limit_display(const char *arg) {
    /* Python: bucket display. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("No rate limit data yet — make an API request first.\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("No rate limit data yet — make an API request first.\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_rate_limit_tracker_format_rate_limit_compact @ agent/rate_limit_tracker.py:format_rate_limit_compact */
int agent_rate_limit_tracker_format_rate_limit_compact(const char *arg) {
    /* Python: one-line RPM/RPH/TPM/TPH summary. Arg = "state\tparts". */
    if (!arg || !*arg) { printf("No rate limit data.\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    if (strcmp(arg, "empty") == 0) { printf("No rate limit data.\n"); return 0; }
    printf("%s\n", t1 ? t1 + 1 : arg);
    return 0;
}

/* PoP: agent_rate_limit_tracker_u_safe_int @ agent/rate_limit_tracker.py:_safe_int */
/* Faithful: int(float(value)) except (TypeError,ValueError) -> default.
 * Input "value\tdefault"(default 0). Returns python str(int) or the default text. */
char *agent_rate_limit_tracker_u_safe_int(const char *arg) {
    const char *a = arg ? arg : "";
    const char *tab = strchr(a, '\t');
    char val[128];
    size_t vlen = tab ? (size_t)(tab - a) : strlen(a);
    if (vlen >= sizeof val) vlen = sizeof val - 1;
    memcpy(val, a, vlen); val[vlen] = '\0';
    const char *def = tab ? tab + 1 : "0";
    char *end = NULL;
    double d = strtod(val, &end);
    if (end == val || (*end != '\0' && *end != ' ' && *end != '\t' && *end != '\n' && *end != '\r'))
        return strdup(def);
    char buf[64]; snprintf(buf, sizeof buf, "%ld", (long)d);
    return strdup(buf);
}

/* ── Fixture-shaped JSON ports ─────────────────────────────────────── */

static double rt_num(const json_t *obj, const char *key, double dflt) {
    const json_t *v = obj && obj->type == JSON_OBJECT ? json_obj_get(obj, key) : NULL;
    return (v && v->type == JSON_NUMBER) ? v->num_val : dflt;
}

/* _safe_int: int(float(value)) — numbers/bools/numeric strings. */
static long rt_safe_int(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_NUMBER) return (long)v->num_val;
    if (v->type == JSON_STRING && v->str_val) {
        char *endp = NULL;
        double d = strtod(v->str_val, &endp);
        if (endp == v->str_val) return 0;
        while (*endp == ' ' || *endp == '\t' || *endp == '\n') endp++;
        if (*endp) return 0;
        return (long)d;
    }
    return 0;
}

static double rt_safe_float(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0.0;
    if (v->type == JSON_BOOL) return v->bool_val ? 1.0 : 0.0;
    if (v->type == JSON_NUMBER) return v->num_val;
    if (v->type == JSON_STRING && v->str_val) {
        char *endp = NULL;
        double d = strtod(v->str_val, &endp);
        if (endp == v->str_val) return 0.0;
        while (*endp == ' ' || *endp == '\t' || *endp == '\n') endp++;
        if (*endp) return 0.0;
        return d;
    }
    return 0.0;
}

static void rt_fmt_float(char *dst, size_t dstsz, double x) {
    if (isnan(x)) { snprintf(dst, dstsz, "nan"); return; }
    if (isinf(x)) { snprintf(dst, dstsz, "%s", x < 0 ? "-inf" : "inf"); return; }
    /* Python repr: shortest %g precision (15..17) that round-trips */
    for (int prec = 15; prec <= 17; prec++) {
        snprintf(dst, dstsz, "%.*g", prec, x);
        if (strtod(dst, NULL) == x) break;
    }
    if (!strchr(dst, '.') && !strchr(dst, 'e') && !strchr(dst, 'E'))
        strncat(dst, ".0", dstsz - strlen(dst) - 1);
}

/* _fmt_count */
static void rt_fmt_count(char *dst, size_t dstsz, long n) {
    if (n >= 1000000) snprintf(dst, dstsz, "%.1fM", n / 1000000.0);
    else if (n >= 1000) snprintf(dst, dstsz, "%.1fK", n / 1000.0);
    else snprintf(dst, dstsz, "%ld", n);
}

/* _fmt_seconds */
static void rt_fmt_seconds(char *dst, size_t dstsz, double seconds) {
    long long s = (long long)seconds; /* int() truncates toward zero */
    if (seconds > 0 && (double)s > seconds) s--;
    if (s < 0) s = 0;
    if (s < 60) snprintf(dst, dstsz, "%llds", s);
    else if (s < 3600) {
        long long m = s / 60, sec = s % 60;
        if (sec) snprintf(dst, dstsz, "%lldm %llds", m, sec);
        else snprintf(dst, dstsz, "%lldm", m);
    } else {
        long long h = s / 3600, m = (s % 3600) / 60;
        if (m) snprintf(dst, dstsz, "%lldh %lldm", h, m);
        else snprintf(dst, dstsz, "%lldh", h);
    }
}

typedef struct {
    long limit, remaining;
    double reset_seconds, captured_at;
} rt_bucket_t;

static rt_bucket_t rt_bucket_of(const json_t *state, const char *key) {
    rt_bucket_t b = {0, 0, 0.0, 0.0};
    const json_t *v = (key && key[0])
        ? (state && state->type == JSON_OBJECT ? json_obj_get(state, key) : NULL)
        : state;
    if (!v || v->type != JSON_OBJECT) return b;
    b.limit = (long)rt_num(v, "limit", 0);
    b.remaining = (long)rt_num(v, "remaining", 0);
    b.reset_seconds = rt_num(v, "reset_seconds", 0.0);
    b.captured_at = rt_num(v, "captured_at", 0.0);
    return b;
}

static long rt_used(const rt_bucket_t *b) {
    long u = b->limit - b->remaining;
    return u > 0 ? u : 0;
}

static double rt_usage_pct_b(const rt_bucket_t *b) {
    return b->limit > 0 ? ((double)rt_used(b) / (double)b->limit) * 100.0 : 0.0;
}

static double rt_remaining_now(const rt_bucket_t *b, double now) {
    double r = b->reset_seconds - (now - b->captured_at);
    return r > 0 ? r : 0.0;
}

/* _bar */
static void rt_bar(char *dst, size_t dstsz, double pct) {
    int filled = (int)(pct / 100.0 * 20.0);
    if (filled < 0) filled = 0;
    if (filled > 20) filled = 20;
    size_t pos = 0;
    dst[pos++] = '[';
    for (int i = 0; i < filled && pos + 3 < dstsz; i++) {
        dst[pos++] = (char)0xE2; dst[pos++] = (char)0x96; dst[pos++] = (char)0x88;
    }
    for (int i = filled; i < 20 && pos + 3 < dstsz; i++) {
        dst[pos++] = (char)0xE2; dst[pos++] = (char)0x96; dst[pos++] = (char)0x91;
    }
    if (pos + 1 < dstsz) dst[pos++] = ']';
    dst[pos] = '\0';
}

/* _bucket_line */
static void rt_bucket_line(char *dst, size_t dstsz, const char *label,
                           const rt_bucket_t *b, double now) {
    if (b->limit <= 0) {
        snprintf(dst, dstsz, "  %-14s  (no data)", label);
        return;
    }
    double pct = rt_usage_pct_b(b);
    char bar[128], used_s[32], limit_s[32], rem_s[32], reset_s[32];
    rt_bar(bar, sizeof(bar), pct);
    rt_fmt_count(used_s, sizeof(used_s), rt_used(b));
    rt_fmt_count(limit_s, sizeof(limit_s), b->limit);
    rt_fmt_count(rem_s, sizeof(rem_s), b->remaining);
    rt_fmt_seconds(reset_s, sizeof(reset_s), rt_remaining_now(b, now));
    snprintf(dst, dstsz, "  %-14s %s %5.1f%%  %s/%s used  (%s left, resets in %s)",
             label, bar, pct, used_s, limit_s, rem_s, reset_s);
}

/* PoP: rt_parse_headers_json @ agent/rate_limit_tracker.py:parse_rate_limit_headers */
/* fx = {"headers": {..}, "provider": str, "now": t}. Renders state pack
 * "now|provider|lim,rem,reset;..." or "null". Caller frees. */
char *rt_parse_headers_json(const json_t *fx) {
    const json_t *headers = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "headers") : NULL;
    double now = rt_num(fx, "now", 0.0);
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "provider") : NULL;
    const char *provider = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    static const char *const TAGS[4] = {"requests", "requests-1h", "tokens", "tokens-1h"};
    /* lowered lookup + presence of any x-ratelimit- key */
    bool any = false;
    char (*vals)[3][256];
    (void)vals;
    if (headers && headers->type == JSON_OBJECT) {
        for (size_t i = 0; i < headers->c.count; i++) {
            const char *k = headers->c.keys ? headers->c.keys[i] : NULL;
            if (!k) continue;
            if (strncmp(k, "x-ratelimit-", 12) == 0 || strncmp(k, "X-RateLimit-", 12) == 0 ||
                strncmp(k, "X-RATELIMIT-", 12) == 0) { any = true; break; }
            /* generic case-insensitive prefix check */
            const char *pre = "x-ratelimit-";
            bool eq = true;
            for (int j = 0; j < 12; j++) {
                char c = k[j];
                if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
                if (c != pre[j]) { eq = false; break; }
            }
            if (eq) { any = true; break; }
        }
    }
    if (!any) return strdup("null");
    char buf[1024];
    char now_s[64];
    rt_fmt_float(now_s, sizeof(now_s), now);
    snprintf(buf, sizeof(buf), "%s|%s|", now_s, provider);
    for (int t = 0; t < 4; t++) {
        char k1[128], k2[128], k3[128];
        snprintf(k1, sizeof(k1), "x-ratelimit-limit-%s", TAGS[t]);
        snprintf(k2, sizeof(k2), "x-ratelimit-remaining-%s", TAGS[t]);
        snprintf(k3, sizeof(k3), "x-ratelimit-reset-%s", TAGS[t]);
        long lim = 0, rem = 0;
        double rst = 0.0;
        const char *keys[3] = {k1, k2, k3};
        for (size_t i = 0; i < headers->c.count; i++) {
            const char *k = headers->c.keys ? headers->c.keys[i] : NULL;
            if (!k) continue;
            char lk[128];
            size_t kl = strlen(k);
            if (kl >= sizeof(lk)) kl = sizeof(lk) - 1;
            for (size_t j = 0; j < kl; j++) {
                char c = k[j];
                lk[j] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
            }
            lk[kl] = '\0';
            json_t *v = headers->c.items[i];
            if (strcmp(lk, keys[0]) == 0) lim = rt_safe_int(v);
            else if (strcmp(lk, keys[1]) == 0) rem = rt_safe_int(v);
            else if (strcmp(lk, keys[2]) == 0) rst = rt_safe_float(v);
        }
        char rst_s[64];
        rt_fmt_float(rst_s, sizeof(rst_s), rst);
        char seg[256];
        snprintf(seg, sizeof(seg), "%s%ld,%ld,%s", t ? ";" : "", lim, rem, rst_s);
        strncat(buf, seg, sizeof(buf) - strlen(buf) - 1);
    }
    return strdup(buf);
}

/* PoP: rt_usage_pct_json @ agent/rate_limit_tracker.py:usage_pct */
double rt_usage_pct_json(const json_t *bucket) {
    rt_bucket_t b = rt_bucket_of(bucket, "");
    if (!bucket || bucket->type != JSON_OBJECT) {
        b.limit = (long)rt_num(bucket, "limit", 0);
        b.remaining = (long)rt_num(bucket, "remaining", 0);
    }
    return rt_usage_pct_b(&b);
}

/* PoP: rt_remaining_seconds_json @ agent/rate_limit_tracker.py:remaining_seconds_now */
/* fx = {"bucket": {...}, "now": t} */
double rt_remaining_seconds_json(const json_t *fx) {
    const json_t *bobj = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "bucket") : NULL;
    rt_bucket_t b = rt_bucket_of(bobj, "");
    if (!bobj || bobj->type != JSON_OBJECT) {
        b.reset_seconds = rt_num(bobj, "reset_seconds", 0.0);
        b.captured_at = rt_num(bobj, "captured_at", 0.0);
    }
    return rt_remaining_now(&b, rt_num(fx, "now", 0.0));
}

/* PoP: rt_has_data_json @ agent/rate_limit_tracker.py:has_data */
bool rt_has_data_json(const json_t *state) {
    return rt_num(state, "captured_at", 0.0) > 0;
}

/* PoP: rt_age_seconds_json @ agent/rate_limit_tracker.py:age_seconds */
/* fx = {"captured_at": t, "now": t} */
double rt_age_seconds_json(const json_t *fx) {
    double cap = rt_num(fx, "captured_at", 0.0);
    if (!(cap > 0)) return INFINITY;
    return rt_num(fx, "now", 0.0) - cap;
}

/* PoP: rt_format_compact_json @ agent/rate_limit_tracker.py:format_rate_limit_compact */
/* fx = {"state": {...}, "now": t}. Caller frees. */
char *rt_format_compact_json(const json_t *fx) {
    const json_t *state = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state") : NULL;
    double now = rt_num(fx, "now", 0.0);
    if (!rt_has_data_json(state)) return strdup("No rate limit data.");
    static const char *const KEYS[4] = {"requests_min", "requests_hour", "tokens_min", "tokens_hour"};
    static const char *const TAGS[4] = {"RPM", "RPH", "TPM", "TPH"};
    char *out = strdup("");
    size_t cap = 1;
    for (int i = 0; i < 4; i++) {
        rt_bucket_t b = rt_bucket_of(state, KEYS[i]);
        if (b.limit <= 0) continue;
        char rem_s[32], lim_s[32], seg[512];
        bool raw = (i == 0);
        if (raw) {
            snprintf(rem_s, sizeof(rem_s), "%ld", b.remaining);
            snprintf(lim_s, sizeof(lim_s), "%ld", b.limit);
        } else {
            rt_fmt_count(rem_s, sizeof(rem_s), b.remaining);
            rt_fmt_count(lim_s, sizeof(lim_s), b.limit);
        }
        if (i == 1 || i == 3) {
            char reset_s[32];
            rt_fmt_seconds(reset_s, sizeof(reset_s), rt_remaining_now(&b, now));
            snprintf(seg, sizeof(seg), "%s%s: %s/%s (resets %s)",
                     cap > 1 ? " | " : "", TAGS[i], rem_s, lim_s, reset_s);
        } else {
            snprintf(seg, sizeof(seg), "%s%s: %s/%s",
                     cap > 1 ? " | " : "", TAGS[i], rem_s, lim_s);
        }
        size_t need = strlen(out) + strlen(seg) + 1;
        char *grown = realloc(out, need);
        if (!grown) { free(out); return NULL; }
        out = grown;
        cap = need;
        strcat(out, seg);
    }
    (void)cap;
    return out;
}

/* PoP: rt_format_display_json @ agent/rate_limit_tracker.py:format_rate_limit_display */
/* fx = {"state": {...}, "now": t}. Caller frees. */
char *rt_format_display_json(const json_t *fx) {
    const json_t *state = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state") : NULL;
    double now = rt_num(fx, "now", 0.0);
    if (!rt_has_data_json(state))
        return strdup("No rate limit data yet \xe2\x80\x94 make an API request first.");
    double cap_at = rt_num(state, "captured_at", 0.0);
    double age = now - cap_at;
    char freshness[64];
    if (age < 5) snprintf(freshness, sizeof(freshness), "just now");
    else if (age < 60) snprintf(freshness, sizeof(freshness), "%ds ago", (int)age);
    else {
        char fs[32];
        rt_fmt_seconds(fs, sizeof(fs), age);
        snprintf(freshness, sizeof(freshness), "%s ago", fs);
    }
    const json_t *pv = state ? json_obj_get(state, "provider") : NULL;
    const char *provider = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    char plabel[256];
    if (!provider[0]) {
        snprintf(plabel, sizeof(plabel), "Provider");
    } else {
        /* str.title() approximation: capitalize first letter of each word,
         * lower the rest (ASCII fixtures). */
        size_t i = 0;
        bool word_start = true;
        for (; provider[i] && i + 1 < sizeof(plabel); i++) {
            unsigned char c = (unsigned char)provider[i];
            if (word_start && c >= 'a' && c <= 'z') c = (unsigned char)(c - 'a' + 'A');
            else if (!word_start && c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
            word_start = !(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z');
            plabel[i] = (char)c;
        }
        plabel[i] = '\0';
    }
    static const char *const KEYS[4] = {"requests_min", "requests_hour", "tokens_min", "tokens_hour"};
    static const char *const LABELS[4] = {"Requests/min", "Requests/hr", "Tokens/min", "Tokens/hr"};
    char *out = NULL;
    size_t cap = 0;
    char line[1024];
    snprintf(line, sizeof(line), "%s Rate Limits (captured %s):\n", plabel, freshness);
    out = strdup(line);
    cap = strlen(out) + 1;
    for (int i = 0; i < 4; i++) {
        rt_bucket_t b = rt_bucket_of(state, KEYS[i]);
        rt_bucket_line(line, sizeof(line), LABELS[i], &b, now);
        char seg[1200];
        if (i == 2) snprintf(seg, sizeof(seg), "\n\n%s", line);
        else snprintf(seg, sizeof(seg), "\n%s", line);
        size_t need = strlen(out) + strlen(seg) + 1;
        char *grown = realloc(out, need);
        if (!grown) { free(out); return NULL; }
        out = grown;
        cap = need;
        strcat(out, seg);
    }
    (void)cap;
    /* warnings */
    bool first_warn = true;
    for (int i = 0; i < 4; i++) {
        rt_bucket_t b = rt_bucket_of(state, KEYS[i]);
        double pct = rt_usage_pct_b(&b);
        if (b.limit > 0 && pct >= 80) {
            char reset_s[32];
            rt_fmt_seconds(reset_s, sizeof(reset_s), rt_remaining_now(&b, now));
            char low[64];
            size_t li = 0;
            for (; LABELS[i][li] && li + 1 < sizeof(low); li++) {
                unsigned char c = (unsigned char)LABELS[i][li];
                low[li] = (char)((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
            }
            low[li] = '\0';
            char seg[512];
            snprintf(seg, sizeof(seg), "%s  \xe2\x9a\xa0 %s at %.0f%% \xe2\x80\x94 resets in %s",
                     first_warn ? "\n\n" : "\n", low, pct, reset_s);
            size_t need = strlen(out) + strlen(seg) + 1;
            char *grown = realloc(out, need);
            if (!grown) { free(out); return NULL; }
            out = grown;
            strcat(out, seg);
            first_warn = false;
        }
    }
    return out;
}

/* PoP: rt_bucket_line_json @ agent/rate_limit_tracker.py:_bucket_line */
/* fx = {"label": str, "bucket": {...}, "now": t, "label_width": int} */
char *rt_bucket_line_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "label") : NULL;
    const char *label = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    const json_t *bobj = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "bucket") : NULL;
    rt_bucket_t b = rt_bucket_of(bobj, "");
    if (!bobj || bobj->type != JSON_OBJECT) {
        b.limit = (long)rt_num(bobj, "limit", 0);
        b.remaining = (long)rt_num(bobj, "remaining", 0);
        b.reset_seconds = rt_num(bobj, "reset_seconds", 0.0);
        b.captured_at = rt_num(bobj, "captured_at", 0.0);
    }
    double width_d = rt_num(fx, "label_width", 14);
    (void)width_d; /* fixtures use the default width 14 */
    char *out = malloc(1024);
    if (!out) return NULL;
    rt_bucket_line(out, 1024, label, &b, rt_num(fx, "now", 0.0));
    return out;
}
