/*
 * memory_status.c — C11 port of gateway/memory_status.py (NS-656).
 *
 * Read side of the gateway memory-pressure story: the heartbeat written by
 * gateway.shutdown_watchdog and the lifecycle sentinel written by
 * gateway.lifecycle_ledger are distilled into the public "memory" block for
 * /api/status. No new sampling, no IPC — two small file reads. Everything is
 * best-effort: a missing/corrupt file degrades to pressure="unknown".
 */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#include "memory_status.h"
#include "slermes_json.h"
#include "lifecycle_ledger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define MEM_CRITICAL_AVAILABLE_KIB     (64LL * 1024)   /* < 64 MiB available */
#define MEM_CRITICAL_AVAILABLE_FRACTION 0.05           /* < 5% of MemTotal */
#define MEM_ELEVATED_AVAILABLE_KIB     (128LL * 1024)  /* < 128 MiB available */
#define MEM_ELEVATED_AVAILABLE_FRACTION 0.15           /* < 15% of MemTotal */
#define MEM_HEARTBEAT_FRESH_TTL_S      150.0
#define MEM_KIB_PER_MB                 1024LL

/* PoP: _mb @ gateway/memory_status.py:_mb */
int _mb(const json_t *kib, long long *out)
{
    if (!kib || kib->type != JSON_NUMBER)
        return 0;
    double v = kib->num_val;
    if (v < 0.0 || v != floor(v))
        return 0;
    if (out)
        *out = (long long)v / MEM_KIB_PER_MB;
    return 1;
}

/* PoP: parse_iso @ gateway/memory_status.py:_parse_iso
 *
 * The reference is `datetime.fromisoformat(value)` with a naive result pinned to UTC, and None on ValueError. That
 * means the port must REJECT what fromisoformat rejects -- a month of 13, a day past the end of its month, an hour of
 * 24, trailing garbage -- instead of letting timegm normalise it (measured: '2026-13-02T03:04:05Z' came back as
 * 2027-01-02 here and as None there), and it must SUBTRACT the offset with its sign (measured: '-05:00' ignored the
 * sign because the scanner skipped the '-' it was looking for).
 */
static int ms_days_in_month(int y, int mo)
{
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mo < 1 || mo > 12) return 0;
    int leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return (mo == 2 && leap) ? 29 : d[mo - 1];
}

int parse_iso(const char *value, long long *epoch_s, int *usec)
{
    if (!value || !*value)
        return 0;
    const char *p = value;
    /* date: YYYY-MM-DD */
    int y = 0, mo = 0, d = 0, used = 0;
    if (sscanf(p, "%d-%d-%d%n", &y, &mo, &d, &used) != 3)
        return 0;
    if (y < 1 || y > 9999 || ms_days_in_month(y, mo) == 0 || d < 1 || d > ms_days_in_month(y, mo))
        return 0;
    p += used;
    int hh = 0, mm = 0, ss = 0;
    long long us = 0;
    if (*p == 'T' || *p == 't' || *p == ' ') {
        p++;
        if (sscanf(p, "%d:%d%n", &hh, &mm, &used) != 2)
            return 0;
        if (hh < 0 || hh > 23 || mm < 0 || mm > 59)
            return 0;
        p += used;
        if (*p == ':') {
            p++;
            if (sscanf(p, "%d%n", &ss, &used) != 1)
                return 0;
            if (ss < 0 || ss > 59)
                return 0;
            p += used;
            if (*p == '.' || *p == ',') {
                p++;
                const char *fs = p;
                while (*p >= '0' && *p <= '9') p++;
                if (p == fs)
                    return 0;
                int digits = (int)(p - fs);
                long long frac = 0;
                for (const char *q = fs; q < p && (q - fs) < 6; q++)
                    frac = frac * 10 + (*q - '0');
                for (int k = digits < 6 ? digits : 6; k < 6; k++)
                    frac *= 10;
                us = frac;
            }
        }
    }
    long tz_offset_s = 0;
    if (*p == 'Z' || *p == 'z') {
        p++;
    } else if (*p == '+' || *p == '-') {
        int sign = (*p == '-') ? -1 : 1;
        p++;
        int th = 0, tm = 0;
        if (sscanf(p, "%2d:%2d%n", &th, &tm, &used) == 2) {
            p += used;
        } else if (sscanf(p, "%2d%2d%n", &th, &tm, &used) == 2) {
            p += used;
        } else if (sscanf(p, "%2d%n", &th, &used) == 1) {
            p += used;
            tm = 0;
        } else {
            return 0;
        }
        if (th < 0 || th > 23 || tm < 0 || tm > 59)
            return 0;
        tz_offset_s = (long)sign * ((long)th * 3600L + (long)tm * 60L);
    }
    if (*p != '\0')  /* fromisoformat rejects trailing characters */
        return 0;
    struct tm tmv;
    memset(&tmv, 0, sizeof(tmv));
    tmv.tm_year = y - 1900;
    tmv.tm_mon = mo - 1;
    tmv.tm_mday = d;
    tmv.tm_hour = hh;
    tmv.tm_min = mm;
    tmv.tm_sec = ss;
    time_t e = timegm(&tmv);
    if (e == (time_t)-1)
        return 0;
    if (epoch_s)
        *epoch_s = (long long)e - (long long)tz_offset_s;
    if (usec)
        *usec = (int)us;
    return 1;
}

/* PoP: classify_pressure @ gateway/memory_status.py:classify_pressure */
const char *classify_pressure(const json_t *available_kib, const json_t *total_kib)
{
    long long avail = 0;
    /* Python guard: int (not bool), >= 0. */
    if (!available_kib || available_kib->type != JSON_NUMBER
        || available_kib->num_val < 0.0
        || available_kib->num_val != floor(available_kib->num_val))
        return "unknown";
    avail = (long long)available_kib->num_val;
    double fraction = -1.0;
    if (total_kib && total_kib->type == JSON_NUMBER
        && total_kib->num_val == floor(total_kib->num_val)
        && total_kib->num_val > 0.0)
        fraction = available_kib->num_val / total_kib->num_val;
    if (avail < MEM_CRITICAL_AVAILABLE_KIB
        || (fraction >= 0.0 && fraction < MEM_CRITICAL_AVAILABLE_FRACTION))
        return "critical";
    if (avail < MEM_ELEVATED_AVAILABLE_KIB
        || (fraction >= 0.0 && fraction < MEM_ELEVATED_AVAILABLE_FRACTION))
        return "elevated";
    return "ok";
}

/* Process SLERMES_HOME fallback (mirrors _process_slermes_home). */
static char *mem_status_home(const char *home)
{
    if (home && *home)
        return strdup(home);
    const char *hh = getenv("SLERMES_HOME");
    if (hh && *hh)
        return strdup(hh);
    const char *h = getenv("HOME");
    char buf[4096];
    snprintf(buf, sizeof(buf), "%s/.slermes", (h && *h) ? h : ".");
    return strdup(buf);
}

/* PoP: read_heartbeat @ gateway/memory_status.py:read_heartbeat */
json_t *read_heartbeat(const char *home)
{
    /* get_loop_heartbeat_path: <home>/state/gateway.heartbeat */
    char *base = mem_status_home(home);
    if (!base)
        return NULL;
    char path[8192];
    snprintf(path, sizeof(path), "%s/state/gateway.heartbeat", base);
    free(base);
    return llg_read_json(path);
}

/* PoP: read_sentinel @ gateway/memory_status.py:read_sentinel */
json_t *read_sentinel(const char *home)
{
    char *path = llg_get_lifecycle_sentinel_path(home);
    if (!path)
        return NULL;
    json_t *out = llg_read_json(path);
    free(path);
    return out;
}

/* Python bool(x) over a JSON value. */
static int mem_json_truthy(const json_t *v)
{
    if (!v || v->type == JSON_NULL)
        return 0;
    switch (v->type) {
    case JSON_BOOL:   return v->bool_val ? 1 : 0;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
    case JSON_ARRAY:  return json_len(v) > 0;
    case JSON_OBJECT: return v->c.count > 0;
    default:          return 0;
    }
}

/* PoP: collect_memory_status @ gateway/memory_status.py:collect_memory_status */
json_t *collect_memory_status(const char *home, double now_epoch_s)
{
    struct timespec ts;
    double moment = now_epoch_s;
    if (moment == 0.0) {
        clock_gettime(CLOCK_REALTIME, &ts);
        moment = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
    }

    json_t *status = json_object();
    json_set(status, "pressure", json_string("unknown"));
    json_set(status, "gateway_rss_mb", json_null());
    json_set(status, "system_total_mb", json_null());
    json_set(status, "system_available_mb", json_null());
    json_set(status, "swap_used_mb", json_null());
    json_set(status, "sampled_at", json_null());
    json_set(status, "last_boot_unclean", json_bool(false));
    json_set(status, "last_boot_suspected_oom", json_bool(false));
    json_set(status, "boot_id", json_null());

    json_t *heartbeat = read_heartbeat(home);
    if (heartbeat) {
        json_t *updated = json_obj_get(heartbeat, "updated_at");
        long long epoch = 0;
        int usec = 0;
        int have_sampled = (updated && updated->type == JSON_STRING
                            && parse_iso(updated->str_val, &epoch, &usec));
        json_t *mem = json_obj_get(heartbeat, "mem");
        if (mem && mem->type == JSON_OBJECT) {
            long long v;
            if (_mb(json_obj_get(mem, "rss_kib"), &v))
                json_set(status, "gateway_rss_mb", json_number((double)v));
            if (_mb(json_obj_get(mem, "mem_total_kib"), &v))
                json_set(status, "system_total_mb", json_number((double)v));
            if (_mb(json_obj_get(mem, "mem_available_kib"), &v))
                json_set(status, "system_available_mb", json_number((double)v));
            if (_mb(json_obj_get(mem, "swap_used_kib"), &v))
                json_set(status, "swap_used_mb", json_number((double)v));
            if (have_sampled) {
                char iso[128];
                /* re-emit via gmtime of the parsed epoch (UTC-normalized) */
                time_t e = (time_t)epoch;
                struct tm g;
                gmtime_r(&e, &g);
                if (usec)
                    snprintf(iso, sizeof(iso),
                             "%04d-%02d-%02dT%02d:%02d:%02d.%06d+00:00",
                             g.tm_year + 1900, g.tm_mon + 1, g.tm_mday,
                             g.tm_hour, g.tm_min, g.tm_sec, usec);
                else
                    snprintf(iso, sizeof(iso),
                             "%04d-%02d-%02dT%02d:%02d:%02d+00:00",
                             g.tm_year + 1900, g.tm_mon + 1, g.tm_mday,
                             g.tm_hour, g.tm_min, g.tm_sec);
                json_set(status, "sampled_at", json_string(iso));
                double age_s = moment - ((double)epoch + (double)usec / 1e6);
                if (age_s >= 0.0 && age_s <= MEM_HEARTBEAT_FRESH_TTL_S) {
                    json_set(status, "pressure", json_string(
                        classify_pressure(json_obj_get(mem, "mem_available_kib"),
                                          json_obj_get(mem, "mem_total_kib"))));
                }
                /* else: stale sample — numbers reported, pressure stays unknown */
            }
        }
        json_free(heartbeat);
    }

    json_t *sentinel = read_sentinel(home);
    if (sentinel) {
        json_set(status, "last_boot_unclean", json_bool(
            mem_json_truthy(json_obj_get(sentinel, "prior_unclean_exit"))));
        json_set(status, "last_boot_suspected_oom", json_bool(
            mem_json_truthy(json_obj_get(sentinel, "prior_suspected_oom"))));
        json_t *started = json_obj_get(sentinel, "started_at");
        if (started && started->type == JSON_STRING && started->str_val
            && started->str_val[0])
            json_set(status, "boot_id", json_string(started->str_val));
        json_free(sentinel);
    }
    return status;
}

/* PoP: gw_memstat_mb_text @ gateway/memory_status.py:_mb
 * python: `None if _nonneg_int(kib) is None else kib // 1024`, where
 * _nonneg_int accepts only real ints >= 0 and REJECTS bools and floats.
 * The C json node stores every number as a double, so 3 and 3.0 are
 * indistinguishable there; this entry point therefore takes the raw config
 * token, which is the only place python's int-vs-float distinction survives.
 * Returns a static "None" or a decimal string.
 */
const char *gw_memstat_mb_text(const char *token) {
    static char out[32];
    if (!token) return "None";
    const char *t = token;
    while (*t == ' ' || *t == '\t' || *t == '\n' || *t == '\r') t++;
    const char *end = t + strlen(t);
    while (end > t && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
    if (t == end) return "None";
    /* python int tokens: optional sign then digits, nothing else */
    const char *d = t;
    if (*d == '-' || *d == '+') d++;
    if (d == end) return "None";
    int neg = (t[0] == '-');
    long long acc = 0;
    for (const char *c = d; c < end; c++) {
        if (*c < '0' || *c > '9') return "None";   /* 3.0, 1e3, "2048", true, [], {} */
        if (acc > (9223372036854775807LL - (*c - '0')) / 10) return "None";
        acc = acc * 10 + (*c - '0');
    }
    if (neg) return "None";                        /* _nonneg_int rejects negatives */
    snprintf(out, sizeof out, "%lld", acc / 1024); /* int // 1024, floor for >= 0 */
    return out;
}

/* PoP: gms_classify_pressure_json @ gateway/memory_status.py:classify_pressure */
/* fx = {"available_kib": any, "total_kib": any} */
char *gms_classify_pressure_json(const json_t *fx) {
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "available_kib") : NULL;
    const json_t *tv = fx ? json_obj_get(fx, "total_kib") : NULL;
    /* _nonneg_int: int (not bool) and >= 0 */
    bool a_ok = av && av->type == JSON_NUMBER &&
                av->num_val == (double)(long long)av->num_val && av->num_val >= 0;
    if (!a_ok) return strdup("unknown");
    long available = (long)av->num_val;
    bool t_ok = tv && tv->type == JSON_NUMBER &&
                tv->num_val == (double)(long long)tv->num_val && tv->num_val >= 0;
    long total = t_ok ? (long)tv->num_val : 0;
    /* _nonneg_int returns None for invalid total; fraction = available/total if total else None.
     * Note: total None is falsy → fraction None. t_ok false → total invalid → treat as 0 for fraction. */
    double fraction = 0;
    bool has_frac = false;
    if (t_ok && total != 0) {
        fraction = (double)available / (double)total;
        has_frac = true;
    }
    static const struct { const char *level; long kib; double frac; } TIERS[] = {
        {"critical", 65536, 0.05}, {"elevated", 131072, 0.15}};
    for (size_t i = 0; i < 2; i++) {
        if (available < TIERS[i].kib || (has_frac && fraction < TIERS[i].frac))
            return strdup(TIERS[i].level);
    }
    return strdup("ok");
}
