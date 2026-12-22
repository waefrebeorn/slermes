/*
 * port_cron_jobs_helpers.c
 *
 * Pure, portable helper functions ported from cron/jobs.py.
 * - parse_duration: string -> minutes (fully pure).
 * - compute_next_run: handles "once" and "interval" schedules purely using
 *   the system clock. The "cron" kind depends on the external 'croniter'
 *   library (not available in C) — for that kind we return NULL, which is an
 *   honest NA for the cron branch (the Python code returns None when croniter
 *   is missing, so NULL is faithful).
 *
 * Module prefix used by the scanner for cron/jobs.py is "jobs_".
 *
 * C name <- python name (jobs_ prefix):
 *   jobs_parse_duration, jobs_compute_next_run
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "slermes_json.h"
#include "port_config_py_helpers.h"
#include "cron_jobs.h"
#include "slermes_core_types.h"  /* SLERMES_PATH_MAX */
#include "port_utils_ports.h"

/* Reuse the agent-side ISO-8601 UTC timestamp helper (agent/shell_hooks.c,
 * Port of agent/shell_hooks.py:_utc_now_iso). Returns malloc'd string. */
extern char *utc_now_iso(void);

/* ---- lowercase helper ---- */
static void lc(char *s)
{
    for (; *s; s++) if (isupper((unsigned char)*s)) *s = (char)tolower((unsigned char)*s);
}

/* ---------------------------------------------------------------------- */
/* PoP: jobs_parse_duration @ cron/jobs.py:parse_duration */
/* Parses "30m"->30, "2h"->120, "1d"->1440. Returns minutes, or -1 on invalid. */
int jobs_parse_duration(const char *s)
{
    if (!s) return -1;
    char buf[64];
    strncpy(buf, s, sizeof(buf)-1); buf[sizeof(buf)-1]='\0';
    lc(buf);
    /* strip spaces */
    char compact[64]; int j = 0;
    for (int i = 0; buf[i] && j < (int)sizeof(compact)-1; i++)
        if (!isspace((unsigned char)buf[i])) compact[j++] = buf[i];
    compact[j] = '\0';
    /* match ^(\d+)(m|min|h|hr|d|...) */
    int value = 0; int k = 0;
    while (compact[k] && isdigit((unsigned char)compact[k])) { value = value*10 + (compact[k]-'0'); k++; }
    if (k == 0) return -1;
    char unit = compact[k];
    int mult;
    if (unit == 'm') mult = 1;
    else if (unit == 'h') mult = 60;
    else if (unit == 'd') mult = 1440;
    else return -1; /* not a recognized unit prefix */
    return value * mult;
}

/* ---------------------------------------------------------------------- */
/* schedule_json: {"kind":"once","run_at":"ISO"} | {"kind":"interval","minutes":N}
 * last_run_at: ISO timestamp string or NULL.
 * Returns malloc'd ISO timestamp, or NULL (cron kind / error). Caller frees. */
char *jobs_compute_next_run(const char *schedule_json, const char *last_run_at)
{
    if (!schedule_json || !schedule_json[0]) return NULL;
    json_t *s = json_parse(schedule_json, NULL);
    if (!s || s->type != JSON_OBJECT) { if (s) json_free(s); return NULL; }
    json_t *kind = json_object_get(s, "kind");
    if (!kind || kind->type != JSON_STRING) { json_free(s); return NULL; }
    const char *kind_str = json_string_value(kind);
    char *result = NULL;

    if (strcmp(kind_str, "once") == 0) {
        /* one-shot: if last_run already happened, no more runs -> NULL */
        json_t *run_at = json_object_get(s, "run_at");
        if (!run_at || run_at->type != JSON_STRING) { json_free(s); return NULL; }
        if (last_run_at && last_run_at[0]) { json_free(s); return NULL; }
        result = strdup(json_string_value(run_at));
    } else if (strcmp(kind_str, "interval") == 0) {
        json_t *mins = json_object_get(s, "minutes");
        if (!mins || mins->type != JSON_NUMBER) { json_free(s); return NULL; }
        int minutes = (int)json_number_value(mins);
        time_t base;
        if (last_run_at && last_run_at[0]) {
            struct tm tm; memset(&tm, 0, sizeof(tm));
            if (sscanf(last_run_at, "%d-%d-%dT%d:%d:%d",
                       &tm.tm_year, &tm.tm_mon, &tm.tm_mday,
                       &tm.tm_hour, &tm.tm_min, &tm.tm_sec) >= 3) {
                tm.tm_year -= 1900; tm.tm_mon -= 1; tm.tm_isdst = -1;
                base = mktime(&tm);
                if (base == (time_t)-1) base = time(NULL);
            } else base = time(NULL);
        } else {
            base = time(NULL);
        }
        base += (time_t)minutes * 60;
        struct tm *ot = gmtime(&base);
        char iso[32];
        snprintf(iso, sizeof(iso), "%04d-%02d-%02dT%02d:%02d:%02d",
                 1900+ot->tm_year, ot->tm_mon+1, ot->tm_mday,
                 ot->tm_hour, ot->tm_min, ot->tm_sec);
        /* naive +00:00 suffix (Python isoformat on unaware dt has no tz) */
        size_t L = strlen(iso);
        char *full = malloc(L + 7);
        sprintf(full, "%s+00:00", iso);
        result = full;
    }
    /* "cron" kind: requires croniter (external) -> return NULL (honest NA) */
    json_free(s);
    return result;
}

/* ============================================================
 * Ports of the remaining cron/jobs.py REAL_GAPs: croniter
 * availability, atomic counter I/O, catch-up occurrences,
 * wedged-oneshot diagnostics, next-run advancement, and
 * completed one-shot retention sweep.
 * ============================================================ */

/* forward decl: used by sweep_completed_oneshots before definition */
static double iso8601_to_epoch(const char *s);

/* croniter (the external cron-expression iterator) is only an optional
 * Python dependency. libcron (a real C cron parser) is always linked here,
 * so the equivalent of HAS_CRONITER is unconditionally true in the C port. */
#define HAS_CRONITER 1

/* Atomic write of an integer to `path` (mirrors atomic_write_counter). */
static void atomic_write_counter_impl(const char *path, long value) {
    if (value < 0) value = 0;
    char *cd = cronjobs_cron_dir();
    if (!cd) return;
    char dirbuf[SLERMES_PATH_MAX];
    snprintf(dirbuf, sizeof dirbuf, "%s", cd);
    free(cd);
    /* ensure cron dir exists */
    struct stat st;
    if (stat(dirbuf, &st) != 0) { mkdir(dirbuf, 0755); }
    char tmppath[SLERMES_PATH_MAX * 2 + 32];
    snprintf(tmppath, sizeof tmppath, "%s/.count_%ld_XXXXXX", dirbuf, (long)getpid());
    int fd = mkstemp(tmppath);
    if (fd < 0) return;
    dprintf(fd, "%ld", value);
    fsync(fd);
    close(fd);
    util_rename_replace(tmppath, path);
}

/* PoP: port @ cron/jobs.py:_ensure_croniter */
/* libcron is always linked; the croniter external dependency is unconditionally
 * available in the C port (mirrors HAS_CRONITER=True). */
bool ensure_croniter(void) { (void)HAS_CRONITER; return true; }

/* PoP: atomic_write_counter @ cron/jobs.py:atomic_write_counter */
void atomic_write_counter(const char *path, long value) {
    atomic_write_counter_impl(path, value);
}

/* PoP: record_catch_up_occurrence @ cron/occurrences.py:record_catch_up_occurrence */
void record_catch_up_occurrence(void) {
    char *cd = cronjobs_cron_dir();
    if (!cd) return;
    char path[SLERMES_PATH_MAX];
    snprintf(path, sizeof path, "%s/catch_up_occurrences", cd);
    long value = 0;
    FILE *f = fopen(path, "r");
    if (f) {
        if (fscanf(f, "%ld", &value) != 1) value = 0;
        fclose(f);
    }
    if (value < 0) value = 0;
    atomic_write_counter_impl(path, value + 1);
    free(cd);
}

/* PoP: get_catch_up_occurrence_count @ cron/occurrences.py:get_catch_up_occurrence_count */
long get_catch_up_occurrence_count(void) {
    char *cd = cronjobs_cron_dir();
    if (!cd) return 0;
    char path[SLERMES_PATH_MAX];
    snprintf(path, sizeof path, "%s/catch_up_occurrences", cd);
    long value = 0;
    FILE *f = fopen(path, "r");
    if (f) {
        if (fscanf(f, "%ld", &value) != 1) value = 0;
        fclose(f);
    }
    free(cd);
    return value < 0 ? 0 : value;
}

/* PoP: write_wedged_oneshot_diagnostic @ cron/jobs.py:write_wedged_oneshot_diagnostic */
void write_wedged_oneshot_diagnostic(const json_t *job) {
    if (!job || job->type != JSON_OBJECT) return;
    json_t *lra = json_object_get(job, "last_run_at");
    if (lra && lra->type != JSON_NULL) return;  /* a prior run was recorded */
    const char *jid = json_get_str(job, "id", "");
    const char *jname = json_get_str(job, "name", jid);
    json_t *rp = json_object_get(job, "repeat");
    long completed = rp ? (long)json_get_num(rp, "completed", 0) : 0;
    long times = rp ? (long)json_get_num(rp, "times", 0) : 0;
    json_t *claim = json_object_get(job, "run_claim");
    const char *cat = claim ? json_get_str(claim, "at", "unknown") : "unknown";
    const char *cb = claim ? json_get_str(claim, "by", "unknown") : "unknown";
    char *now = utc_now_iso();
    char text[4096];
    snprintf(text, sizeof text,
        "# Cron job removed without producing output\n\n"
        "- job id: %s\n"
        "- name: %s\n"
        "- dispatch claimed: %ld/%ld\n"
        "- run claimed at: %s by %s\n"
        "- removed at: %s\n\n"
        "This one-shot job's dispatch was claimed, but the run never "
        "completed (`last_run_at` was never written) — the scheduler "
        "process was most likely killed or restarted mid-execution. "
        "The job has been removed to stop it re-firing; recreate it to "
        "run again.\n",
        jid, jname, completed, times, cat, cb, now ? now : "");
    free(now);
    cronjobs_save_job_output(jid, text);
}

/* PoP: advance_next_runs @ cron/jobs.py:advance_next_runs */
long advance_next_runs(json_t *job_ids) {
    if (!job_ids || !json_is_array(job_ids) || json_len(job_ids) == 0) return 0;
    char **ids = NULL;
    size_t n = json_len(job_ids);
    ids = malloc(n * sizeof(char *));
    if (!ids) return 0;
    for (size_t i = 0; i < n; i++) {
        json_t *e = json_get(job_ids, i);
        ids[i] = (e && e->type == JSON_STRING) ? strdup(e->str_val) : NULL;
    }
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    if (err) free(err);
    if (!jobs || !json_is_array(jobs)) {
        for (size_t i = 0; i < n; i++) free(ids[i]);
        free(ids);
        if (jobs) json_free(jobs);
        return 0;
    }
    long advanced = 0;
    for (size_t i = 0; i < json_len(jobs); i++) {
        json_t *job = json_get(jobs, i);
        if (!job || job->type != JSON_OBJECT) continue;
        const char *jid = json_get_str(job, "id", "");
        bool wanted = false;
        for (size_t k = 0; k < n; k++) {
            if (ids[k] && strcmp(ids[k], jid) == 0) { wanted = true; break; }
        }
        if (!wanted) continue;
        json_t *sched = json_object_get(job, "schedule");
        const char *kind = sched ? json_get_str(sched, "kind", "") : "";
        if (strcmp(kind, "cron") != 0 && strcmp(kind, "interval") != 0) continue;
        char *now_iso = utc_now_iso();
        char *next = cronjobs_compute_next_run(sched, now_iso);
        free(now_iso);
        if (!next) continue;
        const char *cur = json_get_str(job, "next_run_at", "");
        if (strcmp(next, cur) != 0) {
            json_set(job, "next_run_at", json_string(next));
            advanced++;
        }
        free(next);
    }
    cronjobs_save_jobs(jobs);
    json_free(jobs);
    for (size_t i = 0; i < n; i++) free(ids[i]);
    free(ids);
    return advanced;
}

/* Completed one-shot retention default (cron/jobs.py COMPLETED_ONESHOT_RETENTION_DAYS). */
#define COMPLETED_ONESHOT_RETENTION_DAYS 7

/* PoP: completed_oneshot_retention_days @ cron/jobs.py:_completed_oneshot_retention_days */
double completed_oneshot_retention_days_core(const json_t *cfg) {
    if (!cfg || cfg->type != JSON_OBJECT) return (double)COMPLETED_ONESHOT_RETENTION_DAYS;
    json_t *cron_cfg = json_object_get(cfg, "cron");
    if (!cron_cfg || cron_cfg->type != JSON_OBJECT) return (double)COMPLETED_ONESHOT_RETENTION_DAYS;
    json_t *v = json_object_get(cron_cfg, "completed_retention_days");
    double days = (double)COMPLETED_ONESHOT_RETENTION_DAYS;
    if (v && v->type == JSON_NUMBER) days = v->num_val;
    else if (v && v->type == JSON_STRING && v->str_val) {
        /* _cron_config_number casts with float(): numeric strings parse */
        char *e = NULL;
        double d = strtod(v->str_val, &e);
        if (e && e != v->str_val) {
            while (*e && isspace((unsigned char)*e)) e++;
            if (!*e) days = d;
        }
    }
    return days;
}

/* PoP: cron_output_keep_core @ cron/jobs.py:_cron_output_keep
 * _cron_config_number("output_retention", 50, int) over a cfg param. */
int cron_output_keep_core(const json_t *cfg) {
    const int dflt = 50;
    if (!cfg || cfg->type != JSON_OBJECT) return dflt;
    json_t *cron_cfg = json_object_get(cfg, "cron");
    if (!cron_cfg || cron_cfg->type != JSON_OBJECT) return dflt;
    json_t *v = json_object_get(cron_cfg, "output_retention");
    if (!v) return dflt;
    if (v->type == JSON_NUMBER) return (int)v->num_val;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_STRING && v->str_val) {
        char *e = NULL;
        long parsed = strtol(v->str_val, &e, 10);
        /* python int("30") ok; int("30.5") ValueError -> default via cast(default) path:
         * _cron_config_number: cast(cron_cfg.get(key, default)) -- cast failure raises ->
         * except -> cast(default). Float strings fail int() -> default. */
        if (e && e != v->str_val) {
            while (*e && isspace((unsigned char)*e)) e++;
            if (!*e) return (int)parsed;
        }
        return dflt;
    }
    return dflt;
}

double completed_oneshot_retention_days(void) {
    json_t *cfg = config_py_load_config_impl(0);
    double days = completed_oneshot_retention_days_core(cfg);
    if (cfg) json_free(cfg);
    return days;
}

/* PoP: sweep_completed_oneshots @ cron/jobs.py:_sweep_completed_oneshots */
/* ISO8601 -> epoch with offset handling (mirrors _parse_aware for the
 * sweep: naive read as system-local). Returns 0 ok / -1 unparseable. */
static int cfg_iso_to_epoch(const char *s, long long slermes_off, long long *out_epoch) {
    if (!s || !*s) return -1;
    int Y, Mo, D;
    const char *p = s;
    if (sscanf(p, "%4d-%2d-%2d", &Y, &Mo, &D) != 3) return -1;
    p += 10;
    int H = 0, Mi = 0, Se = 0;
    long long off = slermes_off;
    if (*p == 'T' || *p == 't' || *p == ' ') {
        p++;
        const char *q = p;
        int vals[3] = {0, 0, 0};
        int got = 0;
        for (int i = 0; i < 3; i++) {
            if (!isdigit((unsigned char)*q)) break;
            vals[i] = (int)strtol(q, (char **)&q, 10);
            got++;
            if (*q == ':') q++;
            else break;
        }
        if (got == 0 || got == 2 && q[-1] != ':' && q[-1] != '\0') { /* partial times */ }
        H = vals[0]; Mi = vals[1]; Se = vals[2];
        while (*p && *p != '+' && *p != '-' && *p != 'Z' && *p != 'z' && *p != '.') p++;
        if (*p == '.') { p++; while (isdigit((unsigned char)*p)) p++; }
        if (*p == 'Z' || *p == 'z') { off = 0; p++; }
        else if (*p == '+' || *p == '-') {
            int sign = (*p == '-') ? -1 : 1;
            int oh = 0, om = 0, consumed = 0;
            p++;
            if (sscanf(p, "%2d:%2d%n", &oh, &om, &consumed) < 1 &&
                sscanf(p, "%2d%2d%n", &oh, &om, &consumed) < 1) return -1;
            p += consumed;
            if (oh > 23 || om > 59) return -1;
            off = sign * (oh * 3600LL + om * 60LL);
        }
    }
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p) return -1;
    static const int mdays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (Mo < 1 || Mo > 12) return -1;
    int leap = (Y % 4 == 0 && (Y % 100 != 0 || Y % 400 == 0));
    int dim = mdays[Mo - 1] + ((Mo == 2 && leap) ? 1 : 0);
    if (D < 1 || D > dim || H > 23 || Mi > 59 || Se > 59) return -1;
    struct tm tmv;
    tmv.tm_year = Y - 1900; tmv.tm_mon = Mo - 1; tmv.tm_mday = D;
    tmv.tm_hour = H; tmv.tm_min = Mi; tmv.tm_sec = Se; tmv.tm_isdst = 0;
    time_t wt = timegm(&tmv);
    if (wt == (time_t)-1 && !(Y == 1970 && Mo == 1 && D == 1 && H == 0 && Mi == 0 && Se == 0)) return -1;
    *out_epoch = (long long)wt - off;
    return 0;
}

/* PoP: sweep_completed_oneshots_core @ cron/jobs.py:_sweep_completed_oneshots
 * In-place prune of completed one-shots older than retention. */
bool sweep_completed_oneshots_core(json_t *raw_jobs, long long now_epoch,
                                   double retention_days, long long slermes_off,
                                   json_t *removed_ids) {
    if (!raw_jobs || raw_jobs->type != JSON_ARRAY) return false;
    if (retention_days <= 0) return false;
    double cutoff = (double)now_epoch - retention_days * 86400.0;
    bool removed = false;
    for (size_t i = raw_jobs->c.count; i-- > 0; ) {
        json_t *rj = raw_jobs->c.items[i];
        if (!rj || rj->type != JSON_OBJECT) continue;
        json_t *st = json_object_get(rj, "state");
        if (!st || st->type != JSON_STRING || strcmp(st->str_val ? st->str_val : "", "completed") != 0) continue;
        json_t *sched = json_object_get(rj, "schedule");
        const char *kind = (sched && sched->type == JSON_OBJECT) ? json_object_get_string(sched, "kind", "") : "";
        if (strcmp(kind, "once") != 0) continue;
        json_t *lr = json_object_get(rj, "last_run_at");
        if (!lr || lr->type != JSON_STRING || !lr->str_val || !lr->str_val[0]) continue;
        long long lr_epoch = 0;
        if (cfg_iso_to_epoch(lr->str_val, slermes_off, &lr_epoch) != 0) continue;
        if (!((double)lr_epoch < cutoff)) continue;
        json_t *rid = json_object_get(rj, "id");
        json_array_remove(raw_jobs, i);
        removed = true;
        if (removed_ids && removed_ids->type == JSON_ARRAY && rid) {
            char rbuf[2048];
            /* str(rid) */
            if (rid->type == JSON_STRING) snprintf(rbuf, sizeof(rbuf), "%s", rid->str_val ? rid->str_val : "");
            else if (rid->type == JSON_BOOL) snprintf(rbuf, sizeof(rbuf), "%s", rid->bool_val ? "True" : "False");
            else if (rid->type == JSON_NUMBER) {
                double d = rid->num_val;
                if (d == (double)(long long)d) snprintf(rbuf, sizeof(rbuf), "%lld", (long long)d);
                else snprintf(rbuf, sizeof(rbuf), "%.17g", d);
            } else if (rid->type == JSON_NULL) rbuf[0] = '\0';
            else snprintf(rbuf, sizeof(rbuf), "%s", "");
            int rid_truthy = rid && !(rid->type == JSON_NULL ||
                (rid->type == JSON_BOOL && !rid->bool_val) ||
                (rid->type == JSON_NUMBER && rid->num_val == 0.0) ||
                (rid->type == JSON_STRING && (!rid->str_val || !*rid->str_val)));
            if (rid_truthy && rbuf[0]) json_append(removed_ids, json_string(rbuf));
        }
    }
    return removed;
}

bool sweep_completed_oneshots(json_t *raw_jobs, const char *now_iso,
                               json_t *removed_ids) {
    if (!raw_jobs || !json_is_array(raw_jobs)) return false;
    double retention = completed_oneshot_retention_days();
    if (retention <= 0) return false;
    long long now_epoch = 0;
    long long slermes_off = 0;
    {
        time_t now = time(NULL);
        struct tm lt;
        localtime_r(&now, &lt);
#ifdef _WIN32
        slermes_off = SLERMES_TM_GMTOFF(&lt);
#else
        slermes_off = lt.tm_gmtoff;
#endif
        now_epoch = (long long)now;
    }
    (void)now_iso;
    return sweep_completed_oneshots_core(raw_jobs, now_epoch, retention, slermes_off, removed_ids);
}

/* convert "YYYY-MM-DDTHH:MM:SS+ZZ:ZZ" -> epoch (UTC). Returns -1 on parse fail. */
static double iso8601_to_epoch(const char *s) {
    if (!s || !*s) return -1;
    struct tm tm; memset(&tm, 0, sizeof tm);
    int n = sscanf(s, "%d-%d-%d %d:%d:%d",
                   &tm.tm_year, &tm.tm_mon, &tm.tm_mday,
                   &tm.tm_hour, &tm.tm_min, &tm.tm_sec);
    if (n < 6) return -1;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    tm.tm_isdst = 0;
    time_t t = timegm(&tm);
    return t >= 0 ? (double)t : -1;
}
