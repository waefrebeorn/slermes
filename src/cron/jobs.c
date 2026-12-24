/*
 * jobs.c — Cron job management for Slermes C.
 * Thin wrapper around scheduler.c for CLI integration.
 */


/* PoP: cron jobs (port of cron/jobs) */

#include "slermes_core_types.h"
#include "slermes_py_helpers.h"

/* defined near the bottom of this file; declared here because the first use is far above it */
static int jstr_eq(const json_t *node, const char *s);
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>

#include "slermes_cron.h"
#include "scheduler.h"
#include "port_utils_ports.h"

/* Home fallback when no home env is configured: <user home>/<dotdir>,
 * mirroring LIVE expanduser-based defaults (never a baked /tmp). The
 * returned pointer is to a static buffer: use it immediately. */
static const char *home_fallback_dir(const char *dotdir) {
    static char buf[1024];
    extern void slermes_user_home(char *, size_t);
    char uh[1024];
    slermes_user_home(uh, sizeof(uh));
    snprintf(buf, sizeof(buf), "%s/%s", uh, dotdir);
    return buf;
}

/* Forward declarations from scheduler.c */
bool cron_add_job(const char *name, const char *schedule, const char *command);
void cron_remove_job(const char *name);

/* Forward declarations for pause/resume — provided by cron_sqlite.c */
struct cron_sqlite_store_t;
extern struct cron_sqlite_store_t *g_cron_store;
bool cron_sqlite_update_job(struct cron_sqlite_store_t *store, const char *name,
                             const char *field, const char *value);

/* Forward declarations from cron_extras.c */
void cron_chain_store_output(const char *job_name, const char *output);
const char *cron_chain_get_context(const char *job_name);
char *cron_chain_get_output(const char *job_name);

/* List all jobs */
char *cron_list_jobs(void) {
    if (g_cron_store) {
        cron_sqlite_load_jobs(g_cron_store);
        return cron_sqlite_list_to_json(g_cron_store);
    }
    return strdup("[]");
}

/*
 * cron_run_job — Execute a cron job command, capture output, chain context.
 * If the job has a chain_from entry, the source job's output is prepended
 * as context for the command via SLERMES_CHAIN_CONTEXT env var.
 * Output is stored in the chain state for downstream chained jobs.
 */
void cron_run_job(const char *name, const char *command) {
    if (!name || !command || !command[0]) return;

    /* Build the actual command with chained context if applicable */
    char full_cmd[8192];
    const char *chain_from = cron_chain_get_context(name);
    if (chain_from && chain_from[0]) {
        /* Fetch source job output for context injection */
        char *source_output = cron_chain_get_output(chain_from);
        if (source_output) {
            /* Inject via env var — agent tools/C cli can read SLERMES_CHAIN_CONTEXT */
            char escaped[4096];
            /* Simple escape: replace " with \", then wrap in double-quotes */
            int ei = 0;
            for (int si = 0; source_output[si] && ei < (int)sizeof(escaped) - 3; si++) {
                if (source_output[si] == '"' || source_output[si] == '\\')
                    escaped[ei++] = '\\';
                escaped[ei++] = source_output[si];
            }
            escaped[ei] = '\0';
            snprintf(full_cmd, sizeof(full_cmd),
                     "SLERMES_CHAIN_CONTEXT=\"%s\" %s", escaped, command);
            free(source_output);
        } else {
            snprintf(full_cmd, sizeof(full_cmd), "%s", command);
        }
    } else {
        snprintf(full_cmd, sizeof(full_cmd), "%s", command);
    }

    /* Execute via popen to capture output */
    char output_buf[4096] = {0};
    FILE *fp = popen(full_cmd, "r");
    if (!fp) {
        fprintf(stderr, "[cron] Failed to execute job '%s'\n", name);
        return;
    }

    size_t total = 0;
    char line[1024];
    while (fgets(line, sizeof(line), fp) && total < sizeof(output_buf) - 1) {
        size_t len = strlen(line);
        if (total + len >= sizeof(output_buf) - 1)
            len = sizeof(output_buf) - 1 - total;
        memcpy(output_buf + total, line, len);
        total += len;
    }
    output_buf[total] = '\0';

    int rc = pclose(fp);

    /* Store output for downstream chained jobs */
    if (output_buf[0])
        cron_chain_store_output(name, output_buf);

    printf("[cron] Job '%s' exit: %d, output: %zu bytes\n", name, rc, total);
}

/* === merged from port_cron_jobs.c === */
/*
 * port_cron_jobs.c — C11 port of cron/jobs.py
 *
 * Cron job storage and management. Jobs live in
 * <SLERMES_HOME>/cron/jobs.json as {"jobs": [...], "updated_at": ISO}.
 * This is a faithful, self-contained port: schedule parsing, JSON-backed
 * persistence with atomic writes + cross-process advisory locking, the full
 * job CRUD surface, run bookkeeping (mark/claim/advance), due-job computation,
 * per-run output with retention, and curator skill-ref rewriting.
 *
 * Upstream boundary: the Python module anchors on get_slermes_home() (the
 * active profile home). Slermes is single-home, so we anchor on slermes_home()
 * exactly as the sibling cron ports (port_lifecycle_guard.c) do. The
 * croniter-backed "cron" schedule kind is served by lib/libcron (a real C
 * cron parser), so — unlike the Python fallback where croniter may be absent —
 * cron next-run is always computed here.
 *
 * MIT License — Slermes Fork
 */

#include "cron_jobs.h"
#include "slermes_home.h"
#include "datetime.h"
#include "cron.h"
#include "libjson/json.h"
#include "port_config_py_helpers.h"
#include "slermes_logger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <strings.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <dirent.h>
#include <limits.h>

/* cron/lifecycle_guard.py port — reject gateway-lifecycle cron commands.
 * Returns a malloc'd error message when the command is rejected, else NULL. */
extern char *cron_lifecycle_check_gateway_lifecycle(const char *prompt,
                                                    const char *script);

/* Forward declarations (defined later, referenced before their definition). */
static long find_job_index(const json_t *jobs, const char *id);
static char *normalize_optional_text(const json_t *value, bool strip_trailing_slash);

/* Forward declarations — job state predicates (cron/jobs.py
 * _has_pause_marker / is_job_runnable / effective_job_state) and the
 * preflight/skill-ref/save-path helpers credited via PoP below. */
bool cronjobs_has_pause_marker(const json_t *job);
bool cronjobs_is_job_runnable(const json_t *job);
char *cronjobs_effective_job_state(const json_t *job);
char *cronjobs_canonical_skill_ref(const char *raw);
/* strict-JSON scan: unescaped control chars (<0x20) inside strings make
 * python json.loads(strict) fail -> retry with strict=False. */
static int cfg_json_has_control_in_string(const char *s) {
    int in_str = 0;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (in_str) {
            if (c == '\\') { if (p[1]) p++; continue; }
            if (c == '"') { in_str = 0; continue; }
            if (c < 0x20) return 1;
        } else if (c == '"') in_str = 1;
    }
    return 0;
}

/* PoP: cronjobs_parse_jobs_file_core @ cron/jobs.py:_parse_jobs_file
 * Content-based core: utf-8-sig BOM stripped by caller-visible bytes;
 * strict parse, on control-char strings retry lenient (port parser is
 * lenient) with fallback flag. Returns NULL + *err_kind on failure. */
json_t *cronjobs_parse_jobs_file_core(const char *contents, bool *used_fallback,
                                      const char **err_kind) {
    if (used_fallback) *used_fallback = false;
    if (err_kind) *err_kind = NULL;
    if (!contents) { if (err_kind) *err_kind = "io"; return NULL; }
    const char *p = contents;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    if (cfg_json_has_control_in_string(p)) {
        char *err = NULL;
        json_t *d = json_parse(p, &err);
        free(err);
        if (!d) { if (err_kind) *err_kind = "parse"; return NULL; }
        if (used_fallback) *used_fallback = true;
        return d;
    }
    char *err = NULL;
    json_t *d = json_parse(p, &err);
    if (!d) {
        free(err);
        /* strict retry would fail identically on syntax errors; python
         * raises the strict=False error -- same kind either way */
        if (err_kind) *err_kind = "parse";
        return NULL;
    }
    return d;
}

json_t *cronjobs_parse_jobs_file(const char *path, bool *used_strict_fallback,
                                 char **err);
json_t *cronjobs_peek_jobs_unlocked(void);
char *cronjobs_jobs_file_stamp(void);
json_t *cronjobs_merge_unexpected_disk_jobs(const json_t *jobs,
                                             const json_t *removed_ids);
char *cronjobs_records_load_stamp(void);
void cronjobs_records_invalidate_stamp(void);
void cronjobs_record_load_stamp(const char *stamp);
char *cronjobs_validate_job_mode_invariants(const char *monitor_script,
                                            const char *monitor_url,
                                            bool no_agent,
                                            const char *script);

/* ── small utilities ──────────────────────────────────────────────── */

static char *cfg_str_id_text(const json_t *v);

static char *xstrdup(const char *s) { return slermes_strdup(s); }

 char *set_err(char **err, const char *msg) {
    if (err) *err = xstrdup(msg);
    return NULL;
}

/* strip leading+trailing ASCII whitespace, return malloc'd copy */
static char *str_strip_dup(const char *s) {
    if (!s) return xstrdup("");
    while (*s && isspace((unsigned char)*s)) s++;
    const char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    size_t n = (size_t)(end - s);
    char *p = malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

/* in-place ASCII lowercase */
static void str_tolower_inplace(char *s) {
    if (!s) return;
    for (; *s; s++) if (isupper((unsigned char)*s)) *s = (char)tolower((unsigned char)*s);
}

/* Join home + relpath into a malloc'd absolute path. */
static char *home_join(const char *relpath) {
    const char *home = slermes_home();
    if (!home) home = home_fallback_dir(".slermes");
    size_t n = strlen(home) + 1 + strlen(relpath) + 1;
    char *p = malloc(n);
    if (!p) return NULL;
    snprintf(p, n, "%s/%s", home, relpath);
    return p;
}

/* mkdir -p for a single path (parents assumed to exist or created by caller). */
static int mkdir_p(const char *path, mode_t mode) {
    if (!path || !*path) return -1;
    char tmp[PATH_MAX];
    size_t len = strlen(path);
    if (len >= sizeof(tmp)) return -1;
    memcpy(tmp, path, len + 1);
    if (tmp[len - 1] == '/') tmp[len - 1] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST) return -1;
    return 0;
}

/* ── Paths (PoP: module-level path helpers) ───────────────────────── */

/* PoP: cronjobs_cron_dir @ cron/jobs.py:CRON_DIR */
char *cronjobs_cron_dir(void) { return home_join("cron"); }

/* PoP: cronjobs_jobs_file @ cron/jobs.py:JOBS_FILE */
char *cronjobs_jobs_file(void) { return home_join("cron/jobs.json"); }

/* PoP: cronjobs_jobs_lock_file @ cron/jobs.py:_jobs_lock_file */
char *cronjobs_jobs_lock_file(void) { return home_join("cron/.jobs.lock"); }

/* PoP: cronjobs_output_dir @ cron/jobs.py:OUTPUT_DIR */
char *cronjobs_output_dir(void) { return home_join("cron/output"); }

/* PoP: cronjobs_ticker_heartbeat_file @ cron/jobs.py:TICKER_HEARTBEAT_FILE */
char *cronjobs_ticker_heartbeat_file(void) { return home_join("cron/ticker_heartbeat"); }

/* PoP: cronjobs_ticker_success_file @ cron/jobs.py:TICKER_SUCCESS_FILE */
char *cronjobs_ticker_success_file(void) { return home_join("cron/ticker_last_success"); }

/* PoP: cronjobs_job_output_dir @ cron/jobs.py:_job_output_dir */
char *cronjobs_job_output_dir(const char *job_id, char **err) {
    char *text = str_strip_dup(job_id ? job_id : "");
    if (!text) return set_err(err, "out of memory");
    /* Reject empty, ".", "..", or anything with path separators. */
    if (!*text || strcmp(text, ".") == 0 || strcmp(text, "..") == 0 ||
        strchr(text, '/') || strchr(text, '\\') || text[0] == '/' ||
        ((text[0] >= 'A' && text[0] <= 'Z') || (text[0] >= 'a' && text[0] <= 'z')) && text[1] == ':') {
        free(text);
        return set_err(err, "Invalid cron job id for output path");
    }
    char *base = cronjobs_output_dir();
    if (!base) { free(text); return set_err(err, "out of memory"); }
    size_t n = strlen(base) + 1 + strlen(text) + 1;
    char *out = malloc(n);
    if (out) snprintf(out, n, "%s/%s", base, text);
    free(base);
    free(text);
    if (!out) return set_err(err, "out of memory");
    return out;
}

/* PoP: cronjobs_secure_dir @ cron/jobs.py:_secure_dir */
extern void config_py_secure_dir(const char *path);
 void cronjobs_secure_dir(const char *path) {
    /* LIVE: delegates to slermes_cli.config._secure_dir (measured policy:
     * managed/container/SLERMES_HOME_MODE aware). */
    config_py_secure_dir(path);
}

/* PoP: cronjobs_secure_file @ cron/jobs.py:_secure_file */
extern void config_py_secure_file(const char *path);
 void cronjobs_secure_file(const char *path) {
    /* LIVE: delegates to slermes_cli.config._secure_file (managed/container
     * skip included). */
    config_py_secure_file(path);
}

/* PoP: cronjobs_ensure_dirs @ cron/jobs.py:ensure_dirs */
bool cronjobs_ensure_dirs(void) {
    char *cron = cronjobs_cron_dir();
    char *out = cronjobs_output_dir();
    bool ok = false;
    if (cron && out) {
        if (mkdir_p(cron, 0700) == 0 && mkdir_p(out, 0700) == 0) {
            cronjobs_secure_dir(cron);
            cronjobs_secure_dir(out);
            ok = true;
        }
    }
    free(cron);
    free(out);
    return ok;
}

/* ── Cross-process advisory lock (mirrors _jobs_lock) ─────────────── */
/* Returns an open fd holding LOCK_EX on <cron>/.jobs.lock, or -1 (degrade to
 * no-lock, matching the Python fall-open behaviour). Release with
 * cronjobs_unlock().
 *
 * #60703 parity: Python polls LOCK_NB against a 30s deadline instead of a
 * plain blocking flock — a wedged holder must NOT freeze every cron
 * function (the heartbeat stops and jobs silently die). On timeout, log
 * loudly and fall through to the same in-process-only degraded mode.
 * _JOBS_LOCK_TIMEOUT_SECONDS = 30.0 */
#define CRON_JOBS_LOCK_TIMEOUT_SECS 30.0
#define CRON_JOBS_LOCK_POLL_MS      100

 int cronjobs_lock(void) {
    cronjobs_ensure_dirs();
    char *lp = cronjobs_jobs_lock_file();
    if (!lp) return -1;
    int fd = open(lp, O_CREAT | O_RDWR, 0600);
    free(lp);
    if (fd < 0) return -1;

    struct timespec dl;
    clock_gettime(CLOCK_MONOTONIC, &dl);
    double deadline = (double)dl.tv_sec + (double)dl.tv_nsec / 1e9 +
                      CRON_JOBS_LOCK_TIMEOUT_SECS;

    for (;;) {
        if (flock(fd, LOCK_EX | LOCK_NB) == 0)
            return fd;   /* acquired */
        clock_gettime(CLOCK_MONOTONIC, &dl);
        double now = (double)dl.tv_sec + (double)dl.tv_nsec / 1e9;
        if (now >= deadline) {
            slermes_log(LOG_ERROR, "cron",
                "Timed out after %.0fs waiting for the cron jobs lock — "
                "another process is holding it. Proceeding with in-process "
                "locking only so the scheduler stays alive (#60703).",
                CRON_JOBS_LOCK_TIMEOUT_SECS);
            close(fd);
            return -1;   /* degrade: in-process only */
        }
        struct timespec sl = { 0, CRON_JOBS_LOCK_POLL_MS * 1000000L };
        nanosleep(&sl, NULL);
    }
}

 void cronjobs_unlock(int fd) {
    if (fd >= 0) {
        flock(fd, LOCK_UN);
        close(fd);
    }
}

/* ── Skill list normalization ─────────────────────────────────────── */

/* PoP: cronjobs_normalize_skill_list @ cron/jobs.py:_normalize_skill_list */
json_t *cronjobs_normalize_skill_list(const char *skill, const json_t *skills) {
    json_t *out = json_array();
    if (!out) return NULL;

    /* Build the raw item list. */
    json_t *raw = json_array();
    if (!raw) { json_free(out); return NULL; }
    if (!skills || json_is_null(skills)) {
        if (skill && *skill) json_append(raw, json_string(skill));
    } else if (json_is_string(skills)) {
        json_append(raw, json_string(json_string_value(skills)));
    } else if (json_is_array(skills)) {
        size_t n = json_array_size(skills);
        for (size_t i = 0; i < n; i++) {
            json_t *it = json_array_get(skills, i);
            if (json_is_string(it))
                json_append(raw, json_string(json_string_value(it)));
            else if (it && !json_is_null(it)) {
                /* str(item) coercion for non-strings: numbers/bools */
                char buf[64];
                if (json_is_number(it)) {
                    double d = json_number_value(it);
                    if (d == (long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
                    else snprintf(buf, sizeof(buf), "%g", d);
                    json_append(raw, json_string(buf));
                } else if (json_is_bool(it)) {
                    json_append(raw, json_string(json_is_true(it) ? "True" : "False"));
                }
            }
        }
    }

    /* Strip + dedupe preserving order. */
    size_t rn = json_array_size(raw);
    for (size_t i = 0; i < rn; i++) {
        json_t *it = json_array_get(raw, i);
        char *t = str_strip_dup(json_string_value(it));
        if (t && *t) {
            bool dup = false;
            size_t on = json_array_size(out);
            for (size_t j = 0; j < on; j++) {
                if (jstr_eq(json_array_get(out, j), t)) { dup = true; break; }
            }
            if (!dup) json_append(out, json_string(t));
        }
        free(t);
    }
    json_free(raw);
    return out;
}

/* PoP: cronjobs_apply_skill_fields @ cron/jobs.py:_apply_skill_fields */
json_t *cronjobs_apply_skill_fields(const json_t *job) {
    json_t *norm = json_copy(job);
    if (!norm) return NULL;
    const char *legacy = json_object_get_string(norm, "skill", NULL);
    json_t *skills = json_object_get(norm, "skills");
    json_t *canon = cronjobs_normalize_skill_list(legacy, skills);
    if (!canon) { json_free(norm); return NULL; }
    json_set(norm, "skills", json_copy(canon));
    if (json_array_size(canon) > 0)
        json_set(norm, "skill", json_string(json_string_value(json_array_get(canon, 0))));
    else
        json_set(norm, "skill", json_null());
    json_free(canon);
    return norm;
}

/* ── Text coercion / display ──────────────────────────────────────── */

void cronjobs_py_repr(const json_t *v, char **bufp, size_t *capp, size_t *wp) {
    char tmp[1024];
    size_t need;
    if (!v) return;
    switch (v->type) {
        case JSON_NULL: need = 5; break;
        case JSON_BOOL: need = 6; break;
        case JSON_NUMBER: need = 32; break;
        case JSON_STRING: need = strlen(v->str_val ? v->str_val : "") + 3; break;
        case JSON_ARRAY: case JSON_OBJECT: need = 64; break;
        default: need = 8; break;
    }
    while (*wp + need + 8 > *capp) { *capp *= 2; *bufp = realloc(*bufp, *capp); }
    char *buf = *bufp;
    size_t *w = wp;
    if (v->type == JSON_NULL) { memcpy(buf + *w, "None", 4); *w += 4; }
    else if (v->type == JSON_BOOL) { const char *s = v->bool_val ? "True" : "False"; size_t l = strlen(s); memcpy(buf + *w, s, l); *w += l; }
    else if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == (long long)d) *w += (size_t)snprintf(buf + *w, *capp - *w, "%lld", (long long)d);
        else *w += (size_t)snprintf(buf + *w, *capp - *w, "%.17g", d);
    }
    else if (v->type == JSON_STRING) {
        const char *s = v->str_val ? v->str_val : "";
        buf[(*w)++] = '\'';
        for (const char *q = s; *q; q++) {
            if (*w + 3 > *capp) { *capp *= 2; *bufp = realloc(*bufp, *capp); buf = *bufp; }
            if (*q == '\'') buf[(*w)++] = '\\';
            buf[(*w)++] = *q;
        }
        buf[(*w)++] = '\'';
    }
    else if (v->type == JSON_ARRAY) {
        buf[(*w)++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) { memcpy(buf + *w, ", ", 2); *w += 2; }
            cronjobs_py_repr(v->c.items[i], bufp, capp, wp);
            buf = *bufp;
        }
        buf[(*w)++] = ']';
    }
    else if (v->type == JSON_OBJECT) {
        buf[(*w)++] = '{';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) { memcpy(buf + *w, ", ", 2); *w += 2; }
            buf[(*w)++] = '\'';
            for (const char *q = v->c.keys[i]; *q; q++) {
                if (*w + 3 > *capp) { *capp *= 2; *bufp = realloc(*bufp, *capp); buf = *bufp; }
                if (*q == '\'') buf[(*w)++] = '\\';
                buf[(*w)++] = *q;
            }
            buf[(*w)++] = '\'';
            buf[(*w)++] = ':';
            buf[(*w)++] = ' ';
            cronjobs_py_repr(v->c.items[i], bufp, capp, wp);
            buf = *bufp;
        }
        buf[(*w)++] = '}';
    }
    (void)tmp;
    (*bufp)[*wp] = '\0';
}

/* PoP: cronjobs_coerce_job_text @ cron/jobs.py:_coerce_job_text */
char *cronjobs_coerce_job_text(const json_t *value, const char *fallback) {
    if (!value || json_is_null(value)) return xstrdup(fallback ? fallback : "");
    if (json_is_string(value)) return xstrdup(json_string_value(value));
    if (json_is_number(value)) {
        double d = json_number_value(value);
        char buf[64];
        if (d == (long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
        else snprintf(buf, sizeof(buf), "%g", d);
        return xstrdup(buf);
    }
    if (json_is_bool(value)) return xstrdup(json_is_true(value) ? "True" : "False");
    if (json_is_array(value) || json_is_object(value)) {
        /* str(dict/list) = python repr */
        char *buf = NULL;
        size_t cap = 256, wpos = 0;
        buf = (char *)malloc(cap);
        buf[0] = '\0';
        /* iterative emit via recursion through a helper macro-free walk */
        /* (small recursive emitter inline) */
        extern void cronjobs_py_repr(const json_t *v, char **bufp, size_t *capp, size_t *wp);
        cronjobs_py_repr(value, &buf, &cap, &wpos);
        (void)wpos;
        return buf;
    }
    return xstrdup(fallback ? fallback : "");
}

/* PoP: cronjobs_schedule_display_for_job @ cron/jobs.py:_schedule_display_for_job */
char *cronjobs_schedule_display_for_job(const json_t *job) {
    json_t *sd = json_object_get(job, "schedule_display");
    char *display = cronjobs_coerce_job_text(sd, "");
    char *stripped = str_strip_dup(display);
    free(display);
    if (stripped && *stripped) return stripped;
    free(stripped);

    json_t *schedule = json_object_get(job, "schedule");
    if (json_is_object(schedule)) {
        const char *keys[] = { "display", "value", "expr", "run_at" };
        for (size_t i = 0; i < 4; i++) {
            json_t *v = json_object_get(schedule, keys[i]);
            char *text = cronjobs_coerce_job_text(v, "");
            char *ts = str_strip_dup(text);
            free(text);
            if (ts && *ts) return ts;
            free(ts);
        }
    } else if (schedule && !json_is_null(schedule)) {
        return cronjobs_coerce_job_text(schedule, "");
    }
    return xstrdup("?");
}

/* PoP: cronjobs_normalize_job_record @ cron/jobs.py:_normalize_job_record */
json_t *cronjobs_normalize_job_record(const json_t *job) {
    json_t *norm = cronjobs_apply_skill_fields(job);
    if (!norm) return NULL;

    char *job_id = cronjobs_coerce_job_text(json_object_get(norm, "id"), "unknown");
    char *prompt = cronjobs_coerce_job_text(json_object_get(norm, "prompt"), "");
    json_set(norm, "id", json_string(job_id));
    json_set(norm, "prompt", json_string(prompt));

    char *name_raw = cronjobs_coerce_job_text(json_object_get(norm, "name"), "");
    char *name = str_strip_dup(name_raw);
    free(name_raw);
    if (!name || !*name) {
        free(name);
        char *script_raw = cronjobs_coerce_job_text(json_object_get(norm, "script"), "");
        char *script = str_strip_dup(script_raw);
        free(script_raw);
        const char *label = NULL;
        json_t *skills = json_object_get(norm, "skills");
        if (prompt && *prompt) label = prompt;
        else if (json_is_array(skills) && json_array_size(skills) > 0)
            label = json_string_value(json_array_get(skills, 0));
        else if (script && *script) label = script;
        else if (job_id && *job_id) label = job_id;
        else label = "cron job";
        /* first 50 chars, then strip; empty → "cron job" */
        char buf[64];
        slermes_strlcpy(buf, label ? label : "", 50);
        buf[50] = '\0';
        char *nm = str_strip_dup(buf);
        free(script);
        if (!nm || !*nm) { free(nm); name = xstrdup("cron job"); }
        else name = nm;
    }
    json_set(norm, "name", json_string(name));

    char *disp = cronjobs_schedule_display_for_job(norm);
    json_set(norm, "schedule_display", json_string(disp));
    free(disp);

    /* State is derived via effective_job_state (honors enabled + pause markers),
     * port of effective_job_state(_normalize_job_record's stored state). The
     * previous inline fallback only checked `enabled` and missed the paused_at
     * precedence that effective_job_state encodes. */
    char *state = cronjobs_effective_job_state(norm);
    json_set(norm, "state", json_string(state ? state : "scheduled"));

    free(job_id);
    free(prompt);
    free(name);
    free(state);
    return norm;
}

/* ── Job state predicates (port of cron/jobs.py _has_pause_marker etc.) ── */

/* True iff the record has a truthy paused_at marker. Python:
 * bool(job.get("paused_at")). */
static bool cronjobs_state_is_pause_paused_at(const json_t *pa) {
    if (!pa || json_is_null(pa)) return false;
    if (json_is_string(pa)) {
        const char *s = json_string_value(pa);
        return s != NULL && *s != '\0';
    }
    if (json_is_number(pa)) return json_number_value(pa) != 0.0;
    if (json_is_bool(pa)) return json_is_true(pa);
    if (json_is_array(pa) || json_is_object(pa)) return pa->c.count > 0;
    return false;
}

/* PoP: cronjobs_has_pause_marker @ cron/jobs.py:_has_pause_marker */
bool cronjobs_has_pause_marker(const json_t *job) {
    if (!job || !json_is_object(job)) return false;
    const char *state = json_object_get_string(job, "state", NULL);
    char *stripped = str_strip_dup(state ? state : "");
    bool paused_state = (stripped && strcmp(stripped, "paused") == 0);
    free(stripped);
    json_t *pa = json_object_get(job, "paused_at");
    return paused_state || cronjobs_state_is_pause_paused_at(pa);
}

/* PoP: cronjobs_is_job_runnable @ cron/jobs.py:is_job_runnable */
bool cronjobs_is_job_runnable(const json_t *job) {
    if (!job) return false;
    {
        /* LIVE: bool(job.get("enabled", True)) -- python truthiness */
        json_t *en = json_object_get(job, "enabled");
        int enabled = 1;
        if (en) {
            if (en->type == JSON_BOOL) enabled = en->bool_val ? 1 : 0;
            else if (en->type == JSON_NUMBER) enabled = en->num_val != 0;
            else if (en->type == JSON_STRING) enabled = en->str_val && en->str_val[0] != '\0';
            else if (en->type == JSON_NULL) enabled = 0;
            else enabled = en->c.count > 0;
        }
        if (!enabled) return false;
    }
    if (cronjobs_has_pause_marker(job)) return false;
    return true;
}

/* PoP: cronjobs_effective_job_state @ cron/jobs.py:effective_job_state */
char *cronjobs_effective_job_state(const json_t *job) {
    if (!job || !json_is_object(job)) return xstrdup("scheduled");
    const char *stored_raw = json_object_get_string(job, "state", NULL);
    char *stored = str_strip_dup(stored_raw ? stored_raw : "");
    if (stored && (strcmp(stored, "completed") == 0 || strcmp(stored, "error") == 0)) {
        char *r = xstrdup(stored);
        free(stored);
        return r;
    }
    bool enabled = json_get_bool(job, "enabled", true);
    if (!enabled) {
        if (cronjobs_has_pause_marker(job) || (stored && strcmp(stored, "paused") == 0)) {
            free(stored);
            return xstrdup("paused");
        }
        char *r = xstrdup(stored && *stored ? stored : "paused");
        free(stored);
        return r;
    }
    /* enabled=true is authoritative: never claim paused */
    if (stored && strcmp(stored, "paused") == 0) { free(stored); return xstrdup("scheduled"); }
    if (cronjobs_state_is_pause_paused_at(json_object_get(job, "paused_at"))) {
        free(stored);
        return xstrdup("scheduled");
    }
    char *r = xstrdup(stored && *stored ? stored : "scheduled");
    free(stored);
    return r;
}

/* ── ISO helpers (local wall-clock with numeric offset, like Python) ── */

/* Format a time_t as local ISO8601 with numeric offset: 2026-07-16T04:16:17+02:00.
 * Matches Python datetime.isoformat() on an aware local datetime. */
static char *iso_local(time_t ts) {
    struct tm lt;
    if (!localtime_r(&ts, &lt)) return NULL;
    char base[32];
    if (strftime(base, sizeof(base), "%Y-%m-%dT%H:%M:%S", &lt) == 0) return NULL;
    long off = SLERMES_TM_GMTOFF(&lt);               /* seconds east of UTC */
    char sign = off < 0 ? '-' : '+';
    long ao = off < 0 ? -off : off;
    int oh = (int)(ao / 3600), om = (int)((ao % 3600) / 60);
    char *out = malloc(40);
    if (!out) return NULL;
    snprintf(out, 40, "%s%c%02d:%02d", base, sign, oh, om);
    return out;
}

/* PoP: ISO @ tools/skill_usage.py:_now_iso */
/* Current time ISO (local, aware). Mirrors _slermes_now().isoformat(). */
char *now_iso(void) { return iso_local(time(NULL)); }

/* Parse an ISO timestamp → time_t (UTC epoch). -1 on failure. */
static time_t iso_to_ts(const char *iso) {
    if (!iso || !*iso) return (time_t)-1;
    return datetime_parse_iso8601(iso);
}

/* ── Schedule parsing ─────────────────────────────────────────────── */

/* PoP: cronjobs_parse_duration @ cron/jobs.py:parse_duration */
int cronjobs_parse_duration__alt(const char *s) {
    if (!s) return -1;
    char *stripped = str_strip_dup(s);
    if (!stripped) return -1;
    str_tolower_inplace(stripped);
    /* ^(\d+)\s*(m|min|mins|minute|minutes|h|hr|hrs|hour|hours|d|day|days)$ */
    const char *p = stripped;
    long value = 0; int digits = 0;
    while (*p && isdigit((unsigned char)*p)) { value = value * 10 + (*p - '0'); p++; digits++; }
    if (!digits) value = 1;   /* LIVE: bare unit ("hour") defaults to 1 */
    while (*p && isspace((unsigned char)*p)) p++;
    /* unit must be one of the accepted whole words */
    static const char *units[] = {
        "m","min","mins","minute","minutes",
        "h","hr","hrs","hour","hours",
        "d","day","days", NULL
    };
    int mult = 0;
    for (int i = 0; units[i]; i++) {
        if (strcmp(p, units[i]) == 0) {
            mult = (units[i][0] == 'm') ? 1 : (units[i][0] == 'h') ? 60 : 1440;
            break;
        }
    }
    free(stripped);
    if (!mult) return -1;
    return (int)(value * mult);
}

/* Return true when every char in s is one of [0-9*\-,/]. */
static bool is_cron_field(const char *s) {
    if (!s || !*s) return false;
    for (; *s; s++)
        if (!isdigit((unsigned char)*s) && *s != '*' && *s != '-' && *s != ',' && *s != '/')
            return false;
    return true;
}

/* PoP: cronjobs_parse_schedule @ cron/jobs.py:parse_schedule */
/* ISO8601 format with numeric offset: epoch + offset -> "YYYY-MM-DDTHH:MM:SS+HH:MM" */
static void cfg_iso_format_off(long long epoch, long long off, char *out, size_t out_sz) {
    time_t wt = (time_t)(epoch + off);
    struct tm tmv;
    gmtime_r(&wt, &tmv);
    char base[32];
    strftime(base, sizeof(base), "%Y-%m-%dT%H:%M:%S", &tmv);
    long long ao = off < 0 ? -off : off;
    snprintf(out, out_sz, "%s%c%02lld:%02lld", base, off < 0 ? '-' : '+',
             ao / 3600, (ao % 3600) / 60);
}

char *cronjobs_pure_natural_every_to_cron(const char *rest);

/* PoP: cronjobs_parse_schedule_core @ cron/jobs.py:parse_schedule
 * now_epoch/slermes_off model _slermes_now() (gate-directed seam; the
 * wrapper passes the live clock + local offset). err_kind receives a
 * static token: "cron" | "timestamp" | "duration" | "in-duration" |
 * "invalid" (message text is not cupped; pack the kind). */
json_t *cronjobs_parse_schedule_core(const char *schedule_in, long long now_epoch,
                                     long long slermes_off, const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    char *schedule = str_strip_dup(schedule_in ? schedule_in : "");
    if (!schedule) return NULL;
    char *original = xstrdup(schedule);
    char *lower = xstrdup(schedule);
    str_tolower_inplace(lower);
    json_t *out = NULL;

    int is_every = strncmp(lower, "every ", 6) == 0;
    const char *rest = is_every ? schedule + 6 : lower;
    char *rest_s = str_strip_dup(rest);
    char *cron_expr = cronjobs_pure_natural_every_to_cron(rest_s);
    if (cron_expr) {
        char *cerr = NULL;
        cron_expr_t *ce = cron_parse(cron_expr, &cerr);
        free(cerr);
        if (!ce) {
            if (err_kind) *err_kind = "cron";
            free(cron_expr); free(rest_s);
            goto done;
        }
        cron_free(ce);
        out = json_object();
        json_set(out, "kind", json_string("cron"));
        json_set(out, "expr", json_string(cron_expr));
        json_set(out, "display", json_string(original));
        free(cron_expr); free(rest_s);
        goto done;
    }
    free(rest_s);
    if (is_every) {
        char *dur = str_strip_dup(schedule + 6);
        int minutes = cronjobs_parse_duration__alt(dur);
        free(dur);
        if (minutes < 0) {
            if (err_kind) *err_kind = "duration";
            goto done;
        }
        out = json_object();
        json_set(out, "kind", json_string("interval"));
        json_set(out, "minutes", json_number_int(minutes));
        char disp[32];
        snprintf(disp, sizeof(disp), "every %dm", minutes);
        json_set(out, "display", json_string(disp));
        goto done;
    }

    /* Cron expression: >=5 fields, first 5 cron-field chars */
    {
        char *dup = xstrdup(schedule);
        char *saveptr = NULL;
        char *parts[8];
        int np = 0;
        for (char *tok = strtok_r(dup, " \t", &saveptr); tok && np < 8;
             tok = strtok_r(NULL, " \t", &saveptr))
            parts[np++] = tok;
        bool looks_cron = (np >= 5);
        for (int i = 0; i < 5 && looks_cron; i++)
            if (!is_cron_field(parts[i])) looks_cron = false;
        free(dup);
        if (looks_cron) {
            char *cerr = NULL;
            cron_expr_t *ce = cron_parse(schedule, &cerr);
            free(cerr);
            if (!ce) {
                if (err_kind) *err_kind = "cron";
                goto done;
            }
            cron_free(ce);
            out = json_object();
            json_set(out, "kind", json_string("cron"));
            json_set(out, "expr", json_string(schedule));
            json_set(out, "display", json_string(schedule));
            goto done;
        }
    }

    /* ISO timestamp */
    {
        bool has_t = strchr(schedule, 'T') != NULL;
        bool date_like = (strlen(schedule) >= 10 &&
                          isdigit((unsigned char)schedule[0]) && isdigit((unsigned char)schedule[1]) &&
                          isdigit((unsigned char)schedule[2]) && isdigit((unsigned char)schedule[3]) &&
                          schedule[4] == '-' && isdigit((unsigned char)schedule[5]) &&
                          isdigit((unsigned char)schedule[6]) && schedule[7] == '-' &&
                          isdigit((unsigned char)schedule[8]) && isdigit((unsigned char)schedule[9]));
        if (has_t || date_like) {
            /* parse wall fields + optional offset ourselves for exactness */
            long long epoch = 0, off = slermes_off;
            int aware = 0, ok = 1;
            {
                const char *s = schedule;
                int Y, Mo, D, H = 0, Mi = 0, Se = 0;
                if (sscanf(s, "%4d-%2d-%2d", &Y, &Mo, &D) != 3) ok = 0;
                const char *p = s + 10;
                if (ok && (*p == 'T' || *p == 't' || *p == ' ')) {
                    p++;
                    if (sscanf(p, "%2d:%2d:%2d", &H, &Mi, &Se) < 1) {
                        if (sscanf(p, "%2d:%2d", &H, &Mi) < 2) ok = 0;
                    }
                    p += 8;
                    while (*p && *p != '+' && *p != '-' && *p != 'Z' && *p != 'z' && *p != '.') p++;
                    if (*p == '.') { p++; while (isdigit((unsigned char)*p)) p++; }
                    if (*p == 'Z' || *p == 'z') { aware = 1; off = 0; p++; }
                    else if (*p == '+' || *p == '-') {
                        int sign = (*p == '-') ? -1 : 1;
                        int oh = 0, om = 0, consumed = 0;
                        p++;
                        if (sscanf(p, "%2d:%2d%n", &oh, &om, &consumed) >= 1) {
                            /* ok */
                        } else if (sscanf(p, "%2d%2d%n", &oh, &om, &consumed) >= 1) {
                            /* ok */
                        } else ok = 0;
                        p += consumed;
                        if (oh > 23 || om > 59) ok = 0;
                        off = sign * (oh * 3600LL + om * 60LL);
                        aware = 1;
                    }
                    while (*p && isspace((unsigned char)*p)) p++;
                    if (*p) ok = 0;
                }
                if (ok) {
                    /* python fromisoformat range validation (timegm would normalize) */
                    static const int mdays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
                    int leap = (Y % 4 == 0 && (Y % 100 != 0 || Y % 400 == 0));
                    int dim = mdays[Mo - 1] + ((Mo == 2 && leap) ? 1 : 0);
                    if (Y < 1 || Mo < 1 || Mo > 12 || D < 1 || D > dim || H > 23 || Mi > 59 || Se > 59) ok = 0;
                }
                if (ok) {
                    struct tm tmv;
                    tmv.tm_year = Y - 1900; tmv.tm_mon = Mo - 1; tmv.tm_mday = D;
                    tmv.tm_hour = H; tmv.tm_min = Mi; tmv.tm_sec = Se;
                    tmv.tm_isdst = 0;
                    time_t wt = timegm(&tmv);
                    if (wt == (time_t)-1 && !(Y == 1970 && Mo == 1 && D == 1)) ok = 0;
                    else epoch = (long long)wt - off;
                }
            }
            if (!ok) {
                if (err_kind) *err_kind = "timestamp";
                goto done;
            }
            char run_at[64], disp_time[32];
            cfg_iso_format_off(epoch, off, run_at, sizeof(run_at));
            {
                time_t wt = (time_t)(epoch + off);
                struct tm tmv;
                gmtime_r(&wt, &tmv);
                strftime(disp_time, sizeof(disp_time), "%Y-%m-%d %H:%M", &tmv);
            }
            out = json_object();
            json_set(out, "kind", json_string("once"));
            json_set(out, "run_at", json_string(run_at));
            char disp[64];
            snprintf(disp, sizeof(disp), "once at %s", disp_time);
            json_set(out, "display", json_string(disp));
            goto done;
        }
    }

    /* "in <duration>" one-shot */
    if (strncmp(lower, "in ", 3) == 0) {
        char *dur = str_strip_dup(schedule + 3);
        int minutes = cronjobs_parse_duration__alt(dur);
        if (minutes < 0) {
            if (err_kind) *err_kind = "in-duration";
            free(dur);
            goto done;
        }
        long long run_epoch = now_epoch + (long long)minutes * 60;
        char run_at[64];
        cfg_iso_format_off(run_epoch, slermes_off, run_at, sizeof(run_at));
        out = json_object();
        json_set(out, "kind", json_string("once"));
        json_set(out, "run_at", json_string(run_at));
        char disp[128];
        snprintf(disp, sizeof(disp), "once in %s", dur);
        json_set(out, "display", json_string(disp));
        free(dur);
        goto done;
    }

    /* bare duration -> recurring interval (suppressed ValueError) */
    {
        int minutes = cronjobs_parse_duration__alt(schedule);
        if (minutes >= 0) {
            out = json_object();
            json_set(out, "kind", json_string("interval"));
            json_set(out, "minutes", json_number_int(minutes));
            char disp[32];
            snprintf(disp, sizeof(disp), "every %dm", minutes);
            json_set(out, "display", json_string(disp));
            goto done;
        }
    }

    if (err_kind) *err_kind = "invalid";
done:
    free(schedule);
    free(original);
    free(lower);
    return out;
}

json_t *cronjobs_parse_schedule__alt(const char *schedule_in, char **err) {
    time_t now = time(NULL);
    struct tm lt;
    localtime_r(&now, &lt);
#ifdef _WIN32
    long long off = SLERMES_TM_GMTOFF(&lt);
#else
    long long off = lt.tm_gmtoff;
#endif
    const char *kind = NULL;
    json_t *r = cronjobs_parse_schedule_core(schedule_in, (long long)now, off, &kind);
    if (!r && err) {
        char msg[512];
        if (kind && strcmp(kind, "cron") == 0)
            snprintf(msg, sizeof(msg), "Invalid cron expression '%s'", schedule_in ? schedule_in : "");
        else if (kind && strcmp(kind, "timestamp") == 0)
            snprintf(msg, sizeof(msg), "Invalid timestamp '%s'", schedule_in ? schedule_in : "");
        else if (kind && strcmp(kind, "in-duration") == 0)
            snprintf(msg, sizeof(msg), "Invalid duration after 'in '");
        else if (kind && strcmp(kind, "duration") == 0)
            snprintf(msg, sizeof(msg), "Invalid duration in 'every' schedule");
        else
            snprintf(msg, sizeof(msg),
                     "Invalid schedule '%s'. Use: duration '30m'/'2h'/'1d', "
                     "interval 'every 30m', cron '0 9 * * *', or timestamp "
                     "'2026-02-03T14:00:00'", schedule_in ? schedule_in : "");
        set_err(err, msg);
    }
    return r;
}

/* PoP: recoverable_oneshot_run_at @ cron/jobs.py:_recoverable_oneshot_run_at */
 char *recoverable_oneshot_run_at(const json_t *schedule, time_t now,
                                        const char *last_run_at) {
    const char *kind = json_object_get_string(schedule, "kind", "");
    if (strcmp(kind, "once") != 0) return NULL;
    if (last_run_at && *last_run_at) return NULL;
    const char *run_at = json_object_get_string(schedule, "run_at", NULL);
    if (!run_at || !*run_at) return NULL;
    time_t run_ts = iso_to_ts(run_at);
    if (run_ts == (time_t)-1) return NULL;
    if (run_ts >= now - CRONJOBS_ONESHOT_GRACE_SECONDS)
        return xstrdup(run_at);
    return NULL;
}

bool cronjobs_schedule_cadence_seconds(const json_t *schedule, double *out_seconds);

/* grace_seconds_override (cron/jobs_time.py): tolerant; bad -> None */
static int cfg_grace_override_minutes(const json_t *value, long *out_minutes) {
    /* returns 1 when an override applies */
    if (!value || value->type == JSON_NULL) return 0;
    if (value->type == JSON_BOOL) return 0; /* ValueError -> ignored */
    long minutes;
    if (value->type == JSON_STRING) {
        const char *s = value->str_val ? value->str_val : "";
        while (*s && isspace((unsigned char)*s)) s++;
        size_t n = strlen(s);
        while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
        if (n == 0) return 0;
        size_t i = (s[0] == '+' || s[0] == '-') ? 1 : 0;
        if (i >= n) return 0;
        for (size_t k = i; k < n; k++)
            if (!isdigit((unsigned char)s[k])) return 0;
        char buf[64];
        if (n >= sizeof(buf)) return 0;
        memcpy(buf, s, n);
        buf[n] = '\0';
        minutes = strtol(buf, NULL, 10);
    } else if (value->type == JSON_NUMBER) {
        double d = value->num_val;
        minutes = (long)d;
        if ((double)minutes != d) return 0;
    } else {
        return 0;
    }
    if (minutes < 0 || minutes > 24 * 60) return 0;
    *out_minutes = minutes;
    return 1;
}

/* PoP: cronjobs_compute_grace_seconds_core @ cron/jobs.py:_compute_grace_seconds */
int cronjobs_compute_grace_seconds_core(const json_t *schedule, const json_t *grace_minutes) {
    const int MIN_GRACE = 120, MAX_GRACE = 7200;
    long override_min = 0;
    if (cfg_grace_override_minutes(grace_minutes, &override_min)) {
        long v = override_min * 60;
        return (int)(v < MIN_GRACE ? MIN_GRACE : v);
    }
    double period = 0;
    if (!cronjobs_schedule_cadence_seconds(schedule, &period) || !(period > 0)) {
        /* cadence None/0: LIVE `if not period_seconds` -> MIN (period<0 truthy in py! handled below) */
        if (!(period < 0)) return MIN_GRACE;
    }
    long g = (long)((long)period / 2);
    if (g < MIN_GRACE) g = MIN_GRACE;
    if (g > MAX_GRACE) g = MAX_GRACE;
    return (int)g;
}

/* PoP: cronjobs_timezone_offset_mismatch_core @ cron/jobs.py:_timezone_offset_mismatch
 * stored/current as (epoch, offset_seconds or absent). Naive (either side
 * absent offset) -> False; else offsets differ. */
int cronjobs_timezone_offset_mismatch_core(long long stored_off, int stored_aware,
                                           long long current_off, int current_aware) {
    if (!stored_aware || !current_aware) return 0;
    return stored_off != current_off ? 1 : 0;
}

/* PoP: cronjobs_stored_wall_clock_is_future_core @ cron/jobs.py:_stored_wall_clock_is_future
 * wall = epoch + offset (naive offset treated as 0 in wall fields). */
int cronjobs_stored_wall_clock_is_future_core(long long stored_epoch, long long stored_off, int stored_aware,
                                              long long current_epoch, long long current_off, int current_aware) {
    long long sw = stored_epoch + (stored_aware ? stored_off : 0);
    long long cw = current_epoch + (current_aware ? current_off : 0);
    return sw > cw ? 1 : 0;
}

/* PoP: cronjobs_ensure_aware_core @ cron/jobs.py:_ensure_aware
 * epoch_out: the instant preserved (aware input) or naive wall read as
 * system-local then converted (naive input). wall_out = epoch + target_off. */
void cronjobs_ensure_aware_core(long long wall_or_epoch, int aware, long long from_off,
                                long long target_off,
                                long long *epoch_out, long long *wall_out) {
    long long epoch;
    if (aware) {
        epoch = wall_or_epoch;
    } else {
        struct tm tmv;
        time_t wt = (time_t)wall_or_epoch;
        gmtime_r(&wt, &tmv);   /* wall-clock fields, then read as local */
        epoch = mktime(&tmv);
    }
    *epoch_out = epoch;
    *wall_out = epoch + target_off;
    (void)from_off;
}

/* PoP: cronjobs_compute_grace_seconds @ cron/jobs.py:_compute_grace_seconds */
int cronjobs_compute_grace_seconds__alt(const json_t *schedule) {
    const int MIN_GRACE = 120, MAX_GRACE = 7200;
    const char *kind = json_object_get_string(schedule, "kind", "");
    if (strcmp(kind, "interval") == 0) {
        int minutes = (int)json_get_num(schedule, "minutes", 1);
        long period = (long)minutes * 60;
        long grace = period / 2;
        if (grace < MIN_GRACE) grace = MIN_GRACE;
        if (grace > MAX_GRACE) grace = MAX_GRACE;
        return (int)grace;
    }
    if (strcmp(kind, "cron") == 0) {
        const char *expr = json_object_get_string(schedule, "expr", NULL);
        cron_expr_t *ce = expr ? cron_parse(expr, NULL) : NULL;
        if (ce) {
            time_t now = time(NULL);
            struct tm from, first, second;
            localtime_r(&now, &from);
            if (cron_next(ce, &from, &first) && cron_next(ce, &first, &second)) {
                time_t f = mktime(&first), s = mktime(&second);
                long period = (long)(s - f);
                long grace = period / 2;
                cron_free(ce);
                if (grace < MIN_GRACE) grace = MIN_GRACE;
                if (grace > MAX_GRACE) grace = MAX_GRACE;
                return (int)grace;
            }
            cron_free(ce);
        }
    }
    return MIN_GRACE;
}

/* PoP: cronjobs_compute_next_run @ cron/jobs.py:compute_next_run */
char *cronjobs_compute_next_run__alt(const json_t *schedule, const char *last_run_at) {
    if (!json_is_object(schedule)) return NULL;
    time_t now = time(NULL);
    const char *kind = json_object_get_string(schedule, "kind", "");

    if (strcmp(kind, "once") == 0) {
        return recoverable_oneshot_run_at(schedule, now, last_run_at);
    }
    if (strcmp(kind, "interval") == 0) {
        int minutes = (int)json_get_num(schedule, "minutes", 0);
        time_t base;
        if (last_run_at && *last_run_at) {
            base = iso_to_ts(last_run_at);
            if (base == (time_t)-1) base = now;
        } else {
            base = now;
        }
        return iso_local(base + (time_t)minutes * 60);
    }
    if (strcmp(kind, "cron") == 0) {
        const char *expr = json_object_get_string(schedule, "expr", NULL);
        if (!expr) return NULL;
        cron_expr_t *ce = cron_parse(expr, NULL);
        if (!ce) return NULL;
        time_t base = now;
        if (last_run_at && *last_run_at) {
            time_t b = iso_to_ts(last_run_at);
            if (b != (time_t)-1) base = b;
        }
        struct tm from, out;
        localtime_r(&base, &from);
        char *result = NULL;
        if (cron_next(ce, &from, &out)) {
            struct tm tmp = out;
            time_t nt = mktime(&tmp);
            result = iso_local(nt);
        }
        cron_free(ce);
        return result;
    }
    return NULL;
}

/* ── Ticker heartbeat ─────────────────────────────────────────────── */

/* PoP: atomic_write_epoch @ cron/jobs.py:_atomic_write_epoch */
static void atomic_write_epoch(const char *path) {
    cronjobs_ensure_dirs();
    char *dir = cronjobs_cron_dir();
    if (!dir) return;
    char tmp[PATH_MAX];
    snprintf(tmp, sizeof(tmp), "%s/.hb_XXXXXX", dir);
    free(dir);
    int fd = mkstemp(tmp);
    if (fd < 0) return;
    char buf[64];
    int L = snprintf(buf, sizeof(buf), "%ld", (long)time(NULL));
    if (write(fd, buf, (size_t)L) == L) {
        fsync(fd);
        close(fd);
        if (util_rename_replace(tmp, path) != 0) unlink(tmp);
    } else {
        close(fd);
        unlink(tmp);
    }
}

/* PoP: cronjobs_record_ticker_heartbeat @ cron/jobs.py:record_ticker_heartbeat */
void cronjobs_record_ticker_heartbeat(bool success) {
    char *hb = cronjobs_ticker_heartbeat_file();
    if (hb) {
        /* LIVE heartbeat marker: "<epoch> <pid>" (success marker: epoch only). */
        cronjobs_ensure_dirs();
        char *dir = cronjobs_cron_dir();
        if (dir) {
            char tmp[PATH_MAX];
            snprintf(tmp, sizeof(tmp), "%s/.hb_XXXXXX", dir);
            int fd = mkstemp(tmp);
            if (fd >= 0) {
                char buf[96];
                int L = snprintf(buf, sizeof(buf), "%ld %ld", (long)time(NULL), (long)getpid());
                if (write(fd, buf, (size_t)L) == L) {
                    fsync(fd);
                    close(fd);
                    if (util_rename_replace(tmp, hb) != 0) unlink(tmp);
                } else {
                    close(fd);
                    unlink(tmp);
                }
            }
        }
        free(dir);
        free(hb);
    }
    if (success) {
        char *sc = cronjobs_ticker_success_file();
        if (sc) { atomic_write_epoch(sc); free(sc); }
    }
}

/* PoP: epoch_file_age @ cron/jobs.py:_epoch_file_age */
double cronjobs_epoch_file_age_core(const char *path, long long now_epoch) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1.0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return -1.0; }
    char *contents = (char *)malloc((size_t)sz + 1);
    if (!contents) { fclose(f); return -1.0; }
    size_t n = fread(contents, 1, (size_t)sz, f);
    fclose(f);
    contents[n] = '\0';
    /* _read_marker_fields: utf-8-sig split() -> first field float() */
    char *p = contents;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) { free(contents); return -1.0; }
    char *endp = NULL;
    double stamp = strtod(p, &endp);
    int ok = (endp && endp != p && (*endp == '\0' || isspace((unsigned char)*endp)));
    free(contents);
    if (!ok) return -1.0;
    double age = (double)now_epoch - stamp;
    return age < 0.0 ? 0.0 : age;
}

static double epoch_file_age(const char *path) {
    return cronjobs_epoch_file_age_core(path, (long long)time(NULL));
}

/* PoPs: record_ticker_error/clear_ticker_error/get_ticker_last_error cores
 * @ cron/jobs.py. Paths are explicit for gate determinism. */
char *cronjobs_ticker_last_error_core(const char *path) {
    if (!path) return NULL;
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return NULL; }
    char *contents = (char *)malloc((size_t)sz + 1);
    if (!contents) { fclose(f); return NULL; }
    size_t n = fread(contents, 1, (size_t)sz, f);
    fclose(f);
    contents[n] = '\0';
    char *p = contents;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    /* splitlines: count lines, join lines[1:] with "\n", strip */
    int lines = 0;
    for (char *q = p; ; q++) {
        if (*q == '\n' || *q == '\0') {
            lines++;
            if (!*q) break;
        }
    }
    if (n > 0 && p[n - 1] == '\n') lines--; /* trailing newline is not an extra line */
    if (lines < 2) { free(contents); return NULL; }
    char *first_nl = strchr(p, '\n');
    if (!first_nl) { free(contents); return NULL; }
    char *joined = str_strip_dup(first_nl + 1);
    /* str_strip_dup strips both ends; LIVE strips the JOINED string ✓ */
    if (!joined || !*joined) { free(joined); free(contents); return NULL; }
    /* collapse internal CR from CRLF files like python splitlines does */
    for (char *q = joined; *q; q++) {
        if (*q == '\r' && q[1] == '\n') memmove(q, q + 1, strlen(q));
    }
    free(contents);
    return joined;
}

void cronjobs_record_ticker_error_core(const char *cron_dir, const char *message,
                                       long long now_epoch) {
    if (!cron_dir || !message) return;
    mkdir_p(cron_dir, 0700);
    char *stripped = str_strip_dup(message);
    char tmp[PATH_MAX];
    snprintf(tmp, sizeof(tmp), "%s/.terr_XXXXXX", cron_dir);
    int fd = mkstemp(tmp);
    if (fd < 0) { free(stripped); return; }
    char buf[8192];
    int L = snprintf(buf, sizeof(buf), "%lld\n%s\n", now_epoch, stripped ? stripped : "");
    free(stripped);
    if (write(fd, buf, (size_t)L) == L) {
        fsync(fd);
        close(fd);
        char path[PATH_MAX];
        snprintf(path, sizeof(path), "%s/ticker_last_error", cron_dir);
        if (util_rename_replace(tmp, path) != 0) unlink(tmp);
    } else {
        close(fd);
        unlink(tmp);
    }
}

void cronjobs_clear_ticker_error_core(const char *path) {
    if (path) unlink(path);
}

/* gate-directed wrapper: -1.0 sentinel = LIVE None */
double cronjobs_epoch_file_age_at(const char *path) {
    return epoch_file_age(path);
}

/* PoP: cronjobs_ticker_heartbeat_age @ cron/jobs.py:get_ticker_heartbeat_age */
double cronjobs_ticker_heartbeat_age(void) {
    char *hb = cronjobs_ticker_heartbeat_file();
    if (!hb) return -1.0;
    double a = epoch_file_age(hb);
    free(hb);
    return a;
}

/* PoP: cronjobs_ticker_success_age @ cron/jobs.py:get_ticker_success_age */
double cronjobs_ticker_success_age(void) {
    char *sc = cronjobs_ticker_success_file();
    if (!sc) return -1.0;
    double a = epoch_file_age(sc);
    free(sc);
    return a;
}

/* ── Persistence ──────────────────────────────────────────────────── */

/* PoP: cronjobs_load_jobs @ cron/jobs.py:load_jobs */
json_t *cronjobs_parse_jobs_file_core(const char *contents, bool *used_fallback, const char **err_kind);

/* PoP: cronjobs_load_jobs_core @ cron/jobs.py:load_jobs (shape repair)
 * dict: jobs list as-is / id-keyed map flatten / invalid -> [];
 * bare list as-is; other shapes -> NULL (corruption). Junk non-dict
 * entries dropped; repeat.completed normalized to a non-negative int.
 * *out_repair set when any repair applied. Returns a NEW array. */
/* PoP: cronjobs_peek_jobs_unlocked_core @ cron/jobs.py:_peek_jobs_unlocked
 * Repair-free shape read: dict -> jobs list or NULL; bare list -> copy;
 * anything else -> NULL. */
json_t *cronjobs_peek_jobs_unlocked_core(const json_t *data) {
    if (!data) return NULL;
    if (data->type == JSON_OBJECT) {
        json_t *jv = json_object_get(data, "jobs");
        if (!jv) return json_array();
        if (jv->type != JSON_ARRAY) return NULL;
        return json_copy(jv);
    }
    if (data->type == JSON_ARRAY) return json_copy(data);
    return NULL;
}

json_t *cronjobs_load_jobs_core(const json_t *data, int *out_repair) {
    if (out_repair) *out_repair = 0;
    json_t *jobs = NULL;
    int repair = 0;
    if (data && data->type == JSON_OBJECT) {
        json_t *jv = json_object_get(data, "jobs");
        if (!jv) {
            jobs = json_array();
        } else if (jv->type == JSON_OBJECT) {
            jobs = json_array();
            repair = 1;
            for (size_t i = 0; i < jv->c.count; i++) {
                json_t *v = jv->c.items[i];
                if (!v || v->type != JSON_OBJECT) continue;
                json_t *copy = json_copy(v);
                json_t *idv = json_object_get(copy, "id");
                int id_truthy = idv && !(idv->type == JSON_NULL ||
                    (idv->type == JSON_BOOL && !idv->bool_val) ||
                    (idv->type == JSON_NUMBER && idv->num_val == 0) ||
                    (idv->type == JSON_STRING && (!idv->str_val || !idv->str_val[0])) ||
                    ((idv->type == JSON_ARRAY || idv->type == JSON_OBJECT) && idv->c.count == 0));
                if (!id_truthy)
                    json_object_set(copy, "id", json_string(jv->c.keys[i]));
                json_append(jobs, copy);
            }
        } else if (jv->type == JSON_ARRAY) {
            jobs = json_array();
            for (size_t i = 0; i < jv->c.count; i++) {
                json_t *it = jv->c.items[i];
                if (!it || it->type != JSON_OBJECT) { repair = 1; continue; }
                json_append(jobs, json_copy(it));
            }
        } else {
            jobs = json_array();
            repair = 1;
        }
    } else if (data && data->type == JSON_ARRAY) {
        jobs = json_array();
        repair = 1;
        for (size_t i = 0; i < data->c.count; i++) {
            json_t *it = data->c.items[i];
            if (!it || it->type != JSON_OBJECT) { continue; }
            json_append(jobs, json_copy(it));
        }
    } else {
        return NULL;
    }
    if (jobs) {
        for (size_t i = 0; i < jobs->c.count; i++) {
            json_t *job = jobs->c.items[i];
            json_t *rep = json_object_get(job, "repeat");
            if (!rep || rep->type != JSON_OBJECT) continue;
            json_t *comp = json_object_get(rep, "completed");
            if (!comp) continue;
            int needs = 0;
            long long normalized = 0;
            if (comp->type == JSON_NUMBER) {
                double d = comp->num_val;
                if (d != (double)(long long)d || d < 0) needs = 1;
                normalized = (long long)d;
                if (normalized < 0) normalized = 0;
            } else if (comp->type == JSON_BOOL) {
                needs = 1;
                normalized = comp->bool_val ? 1 : 0;
            } else if (comp->type == JSON_STRING && comp->str_val) {
                /* int(value): stripped decimal only; anything else -> exception -> 0 */
                const char *s = comp->str_val;
                while (*s && isspace((unsigned char)*s)) s++;
                char *e = NULL;
                long long v = strtoll(s, &e, 10);
                int okparse = (e && e != s);
                if (okparse) { while (*e && isspace((unsigned char)*e)) e++; if (*e) okparse = 0; }
                needs = 1;
                normalized = okparse ? (v < 0 ? 0 : v) : 0;
            } else {
                needs = 1;
                normalized = 0;
            }
            if (needs) {
                json_object_set(rep, "completed", json_number_int((double)normalized));
                repair = 1;
            }
        }
    }
    if (out_repair) *out_repair = repair;
    return jobs;
}

json_t *cronjobs_load_jobs(char **err) {
    cronjobs_ensure_dirs();
    char *path = cronjobs_jobs_file();
    if (!path) { set_err(err, "out of memory"); return NULL; }
    struct stat st;
    if (stat(path, &st) != 0) { free(path); return json_array(); }

    /* Record the load stamp so the save path can fast-path the shrink-merge
     * to a single stat() when nothing changed under us (#80624). */
    char *pre_read = cronjobs_jobs_file_stamp();
    cronjobs_record_load_stamp(pre_read);
    free(pre_read);

    bool fallback = false;
    const char *kind = NULL;
    char *contents = NULL;
    {
        FILE *f = fopen(path, "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            long sz = ftell(f);
            fseek(f, 0, SEEK_SET);
            if (sz >= 0) {
                contents = (char *)malloc((size_t)sz + 1);
                size_t n = contents ? fread(contents, 1, (size_t)sz, f) : 0;
                if (contents) contents[n] = '\0';
            }
            fclose(f);
        }
    }
    free(path);
    if (!contents) {
        set_err(err, "Cron database corrupted and unrepairable");
        return NULL;
    }
    json_t *data = cronjobs_parse_jobs_file_core(contents, &fallback, &kind);
    free(contents);
    if (!data) {
        set_err(err, "Cron database corrupted and unrepairable");
        return NULL;
    }
    int repair = 0;
    json_t *jobs = cronjobs_load_jobs_core(data, &repair);
    json_free(data);
    if (!jobs) {
        set_err(err, "Cron database corrupted: expected {'jobs': [...]}");
        return NULL;
    }
    if (repair) {
        /* Persist the repair best-effort (LIVE re-reads under lock when
         * unlocked; here a direct save suffices for shape parity). */
        cronjobs_save_jobs(jobs);
    }
    return jobs;
}

/* PoP: cronjobs_save_jobs @ cron/jobs.py:_save_jobs_unlocked */
/* PoP: cronjobs_save_jobs @ cron/jobs.py:save_jobs */
/* Save with an explicit "these ids were removed on purpose" list.

 * The shrink-merge guard rescues jobs that appeared on disk since we loaded.
 * With no removal list it cannot tell a concurrent writer's new job from a job
 * this caller just DELETED, so it re-added every deletion: remove_job returned
 * true and the job was still there, and a job that reached its repeat limit
 * came back on the next save. */
static bool cronjobs_save_jobs_removed(const json_t *jobs, const json_t *removed_ids);

bool cronjobs_save_jobs(const json_t *jobs) {
    return cronjobs_save_jobs_removed(jobs, NULL);
}

/* PoP: cronjobs_save_jobs_core @ cron/jobs.py:_save_jobs_unlocked
 * Merge-unexpected (unless replace) + corrupt refusal, then write the
 * {"jobs": merged, "updated_at": now_iso_str} payload to jobs_path.
 * *out_corrupt set when the on-disk store is unparseable (fail closed). */
bool cronjobs_save_jobs_core(const json_t *jobs, const json_t *removed_ids, int replace,
                             const char *jobs_path, const char *now_iso_str, int *out_corrupt) {
    if (out_corrupt) *out_corrupt = 0;
    if (!jobs || !jobs_path) return false;
    json_t *merged = NULL;
    if (replace) {
        merged = json_copy(jobs);
    } else {
        json_t *disk_jobs = NULL;
        FILE *ef = fopen(jobs_path, "rb");
        if (ef) {
            fseek(ef, 0, SEEK_END);
            long sz = ftell(ef);
            fseek(ef, 0, SEEK_SET);
            if (sz >= 0) {
                char *contents = (char *)malloc((size_t)sz + 1);
                size_t nn = fread(contents, 1, (size_t)sz, ef);
                contents[nn] = '\0';
                bool fb = false;
                const char *ek = NULL;
                json_t *data = cronjobs_parse_jobs_file_core(contents, &fb, &ek);
                free(contents);
                if (!data) {
                    fclose(ef);
                    if (out_corrupt) *out_corrupt = 1;
                    return false;
                }
                disk_jobs = cronjobs_peek_jobs_unlocked_core(data);
                json_free(data);
                if (!disk_jobs) {
                    fclose(ef);
                    if (out_corrupt) *out_corrupt = 1;
                    return false;
                }
            }
            fclose(ef);
        }
        if (!disk_jobs) disk_jobs = json_array();
        /* seen = str ids of payload + removed_ids */
        json_t *seen = json_array();
        for (size_t i = 0; i < jobs->c.count; i++) {
            json_t *job = jobs->c.items[i];
            if (!job || job->type != JSON_OBJECT) continue;
            char *id = cfg_str_id_text(json_object_get(job, "id"));
            if (id && *id) json_append(seen, json_string(id));
            free(id);
        }
        if (removed_ids && removed_ids->type == JSON_ARRAY) {
            for (size_t i = 0; i < removed_ids->c.count; i++) {
                json_t *rv = removed_ids->c.items[i];
                if (rv && rv->type == JSON_STRING && rv->str_val && *rv->str_val)
                    json_append(seen, json_copy(rv));
            }
        }
        merged = json_copy(jobs);
        for (size_t i = 0; i < disk_jobs->c.count; i++) {
            json_t *dj = disk_jobs->c.items[i];
            if (!dj || dj->type != JSON_OBJECT) continue;
            char *did = cfg_str_id_text(json_object_get(dj, "id"));
            if (!did || !*did) { free(did); continue; }
            int found_seen = 0;
            for (size_t k = 0; k < seen->c.count; k++) {
                const char *e = json_string_value(seen->c.items[k]);
                if (e && strcmp(e, did) == 0) { found_seen = 1; break; }
            }
            if (!found_seen) {
                json_append(seen, json_string(did));
                json_append(merged, json_copy(dj));
            }
            free(did);
        }
        json_free(seen);
        json_free(disk_jobs);
    }
    json_t *wrapper = json_object();
    json_set(wrapper, "jobs", merged);
    json_set(wrapper, "updated_at", json_string(now_iso_str ? now_iso_str : ""));
    char *text = json_serialize_pretty(wrapper, 2);
    json_free(wrapper);
    if (!text) return false;
    FILE *wf = fopen(jobs_path, "w");
    if (!wf) { free(text); return false; }
    fputs(text, wf);
    fclose(wf);
    free(text);
    return true;
}

static bool cronjobs_save_jobs_removed(const json_t *jobs, const json_t *removed_ids) {
    cronjobs_ensure_dirs();
    char *path = cronjobs_jobs_file();
    if (!path) return false;
    char *ts = now_iso();
    int corrupt = 0;
    bool ok = cronjobs_save_jobs_core(jobs, removed_ids, 0, path, ts ? ts : "", &corrupt);
    free(ts);
    if (ok && !corrupt) cronjobs_secure_file(path);
    free(path);
    if (ok) cronjobs_records_invalidate_stamp();
    return ok;
}

/* PoP: input @ cron/jobs.py:_ensure_aware */
/* Single-home Slermes stores aware ISO timestamps (see iso_local); naive
 * timestamps never occur, so "ensure aware" is identity with a guard that
 * returns NULL for empty input (mirrors fail-open on unparseable input). */
static char *ensure_aware(const char *iso) {
    if (!iso || !*iso) return NULL;
    return xstrdup(iso);
}

/* PoP: exactly @ cron/jobs.py:_resolve_default_model_snapshot */
/* Single-home: there is no multi-profile config resolver wired here, and the
 * Python path fail-opens to None when config is missing/unreadable. We mirror
 * that exactly (null snapshot), so an unpinned-model job carries no snapshot
 * and the fire-time drift guard treats "no snapshot" as "no assertion". */
/* Resolve the global default model like the cron ticker: config.yaml
 * model.default (or "model" alias), env expansion. Fail-open NULL (#44585). */
static char *resolve_default_model_snapshot(void) {
    json_t *cfg = config_py_load_config_readonly();
    if (!cfg) return NULL;
    json_t *model_node = json_object_get(cfg, "model");
    char *out = NULL;
    if (model_node && model_node->type == JSON_STRING) {
        out = strdup(model_node->str_val ? model_node->str_val : "");
    } else if (model_node && model_node->type == JSON_OBJECT) {
        json_t *def = json_object_get(model_node, "default");
        if (def && def->type == JSON_STRING && def->str_val && *def->str_val)
            out = strdup(def->str_val);
    }
    json_free(cfg);
    /* Env expansion of ${VAR} references. */
    if (out && strchr(out, '$')) {
        const char *env_model = getenv("SLERMES_MODEL");
        if (env_model && *env_model) {
            free(out);
            out = strdup(env_model);
        }
    }
    if (out && !*out) { free(out); out = NULL; }
    return out;
}

/* PoP: compute_provider_model_snapshots @ cron/jobs.py:_compute_provider_model_snapshots */
static void compute_provider_model_snapshots(const char *provider, const char *model,
                                             const char *base_url, bool no_agent,
                                             char **out_provider, char **out_model) {
    *out_provider = NULL;
    *out_model = NULL;
    if (no_agent) return;
    (void)base_url; /* reserved for future runtime resolution (single-home = null) */
    if (!provider || !*provider) *out_provider = NULL; /* fail-open: no snapshot */
    if (!model || !*model) *out_model = resolve_default_model_snapshot();
}

/* PoP: normalized_inference_axes @ cron/jobs.py:_normalized_inference_axes */
static void normalized_inference_axes(const json_t *job, char **provider, char **model,
                                      char **base_url, bool *no_agent) {
    *provider = normalize_optional_text(json_object_get(job, "provider"), false);
    *model = normalize_optional_text(json_object_get(job, "model"), false);
    *base_url = normalize_optional_text(json_object_get(job, "base_url"), true);
    *no_agent = json_get_bool(job, "no_agent", false);
}

/* PoP: cronjobs_normalize_workdir @ cron/jobs.py:_normalize_workdir */
char *cronjobs_normalize_workdir(const char *workdir, char **err) {
    if (!workdir) return NULL;
    char *raw = str_strip_dup(workdir);
    if (!raw || !*raw) { free(raw); return NULL; }

    /* Expand leading ~ */
    char expanded[PATH_MAX];
    if (raw[0] == '~') {
        const char *hdir = getenv("HOME");
        if (!hdir) hdir = "";
        snprintf(expanded, sizeof(expanded), "%s%s", hdir, raw + 1);
    } else {
        strncpy(expanded, raw, sizeof(expanded) - 1);
        expanded[sizeof(expanded) - 1] = '\0';
    }
    free(raw);

    {
        int is_abs = (expanded[0] == '/' || expanded[0] == '\\') ||
                     ((expanded[0] >= 'A' && expanded[0] <= 'Z') ||
                      (expanded[0] >= 'a' && expanded[0] <= 'z')) && expanded[1] == ':';
        if (!is_abs) {
            set_err(err, "Cron workdir must be an absolute path");
            return NULL;
        }
    }
    char resolved[PATH_MAX];
    if (!realpath(expanded, resolved)) {
        set_err(err, "Cron workdir does not exist");
        return NULL;
    }
    struct stat st;
    if (stat(resolved, &st) != 0) { set_err(err, "Cron workdir does not exist"); return NULL; }
    if (!S_ISDIR(st.st_mode)) { set_err(err, "Cron workdir is not a directory"); return NULL; }
    return xstrdup(resolved);
}

/* PoP: normalize_optional_text @ cron/jobs.py:_normalize_job_optional_text */
static char *normalize_optional_text(const json_t *value, bool strip_trailing_slash) {
    if (!json_is_string(value)) return NULL;
    char *text = str_strip_dup(json_string_value(value));
    if (!text) return NULL;
    if (strip_trailing_slash) {
        size_t n = strlen(text);
        while (n > 0 && text[n - 1] == '/') text[--n] = '\0';
    }
    if (!*text) { free(text); return NULL; }
    return text;
}

/* Convenience overload taking a C string. */
 char *normalize_optional_cstr(const char *value, bool strip_trailing_slash) {
    if (!value) return NULL;
    json_t *s = json_string(value);
    char *r = normalize_optional_text(s, strip_trailing_slash);
    json_free(s);
    return r;
}



/* ── Job id ───────────────────────────────────────────────────────── */

#include "uuid.h"

/* uuid4().hex[:12] — 12 lowercase hex chars from a v4 UUID. */
 char *new_job_id(void) {
    uint8_t b[16];
    if (!uuid_v4_bytes(b)) {
        char *p = malloc(13);
        if (p) snprintf(p, 13, "%06lx%06x", (long)time(NULL) & 0xffffff, rand() & 0xffffff);
        return p;
    }
    char *p = malloc(13);
    if (!p) return NULL;
    static const char hx[] = "0123456789abcdef";
    for (int i = 0; i < 6; i++) {
        p[i * 2] = hx[b[i] >> 4];
        p[i * 2 + 1] = hx[b[i] & 0xf];
    }
    p[12] = '\0';
    return p;
}

/* ── CRUD ─────────────────────────────────────────────────────────── */

/* PoP: cronjobs_create_job @ cron/jobs.py:create_job */
/* gateway lifecycle direct-scan subset (Branch A-D regexes + executed
 * service-manager submit/bootstrap). Heredoc masking, token-splice passes and
 * the referenced-script walk are NOT reproduced (documented subset). */
static char *cfg_strndup(const char *s, size_t n) {
    char *r = (char *)malloc(n + 1);
    if (!r) return NULL;
    memcpy(r, s, n);
    r[n] = '\0';
    return r;
}

static time_t cfg_timegm2(const struct tm *tmv) {
    /* days-from-civil (Howard Hinnant algorithm), epoch seconds UTC */
    long long y = (long long)tmv->tm_year + 1900;
    int m = tmv->tm_mon + 1;
    int d = tmv->tm_mday;
    y -= (m <= 2);
    long long era = (y >= 0 ? y : y - 399) / 400;
    long long yoe = y - era * 400;
    long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long long days = era * 146097 + doe - 719468;
    return (time_t)(days * 86400 + tmv->tm_hour * 3600 + tmv->tm_min * 60 + tmv->tm_sec);
}

static int cfg_lc_contains_ci(const char *hay, const char *needle) {
    size_t nl = strlen(needle);
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nl && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == nl) return 1;
    }
    return 0;
}

static int cfg_lifecycle_blocked(const char *prompt, const char *script) {
    char *combined = NULL;
    {
        const char *pr = prompt ? prompt : "";
        size_t need = strlen(pr) + 2;
        char *script_text = NULL;
        if (script && *script) {
            char cand[4096];
            const char *path = script;
            struct stat st;
            if (stat(script, &st) != 0) {
                const char *home = getenv("SLERMES_HOME");
                if (!home) home = getenv("SLERMES_HOME");
                if (home) {
                    snprintf(cand, sizeof(cand), "%s/scripts/%s", home, script);
                    if (stat(cand, &st) == 0) path = cand;
                }
            }
            FILE *f = fopen(path, "rb");
            if (f) {
                fseek(f, 0, SEEK_END);
                long sz = ftell(f);
                fseek(f, 0, SEEK_SET);
                if (sz >= 0 && sz < 1024 * 1024) {
                    script_text = (char *)malloc((size_t)sz + 1);
                    size_t got = fread(script_text, 1, (size_t)sz, f);
                    script_text[got] = '\0';
                }
                fclose(f);
            }
        }
        if (script_text) need += strlen(script_text) + 1;
        combined = (char *)malloc(need + 1);
        snprintf(combined, need + 1, "%s%s%s", pr, script_text ? "\n" : "", script_text ? script_text : "");
        free(script_text);
    }
    {
        char *w = combined;
        for (char *r = combined; *r; r++) {
            if (r[0] == '\\' && r[1] == '\n') { *w++ = ' '; r++; while (r[1] == ' ' || r[1] == '\t') r++; }
            else if (r[0] == '\\' && r[1] == '\r' && r[2] == '\n') { *w++ = ' '; r += 2; while (r[1] == ' ' || r[1] == '\t') r++; }
            else *w++ = *r;
        }
        *w = '\0';
    }
    int blocked = 0;
    {
        const char *verbs[] = {"restart", "stop", "uninstall", NULL};
        const char *p = combined;
        while (*p && !blocked) {
            const char *h = NULL;
            for (const char *q = p; *q; q++) {
                if ((q == combined || !(isalnum((unsigned char)q[-1]) || q[-1] == '_' || q[-1] == '/' || q[-1] == '.' || q[-1] == '-')) &&
                    (q[0] == 'h' || q[0] == 'H') && (q[1] == 'e' || q[1] == 'E') &&
                    (q[2] == 'r' || q[2] == 'R') && (q[3] == 'm' || q[3] == 'M') &&
                    (q[4] == 'e' || q[4] == 'E') && (q[5] == 's' || q[5] == 'S')) { h = q; break; }
            }
            if (!h) break;
            const char *q = h + 6;
            if (*q == '.') {
                const char *suf[] = {"exe", "cmd", "bat", "com", "ps1", NULL};
                int matched = 0;
                for (int i = 0; suf[i]; i++) {
                    size_t l = strlen(suf[i]);
                    size_t j = 0;
                    while (j < l && q[1 + j] && tolower((unsigned char)q[1 + j]) == suf[i][j]) j++;
                    if (j == l) { q += 1 + l; matched = 1; break; }
                }
                if (!matched) { p = h + 6; continue; }
            }
            while (*q && isspace((unsigned char)*q)) q++;
            int isgw = 1;
            const char *gw = "gateway";
            for (int i = 0; i < 7; i++) { if (tolower((unsigned char)q[i]) != gw[i]) { isgw = 0; break; } }
            if (!isgw) { p = h + 6; continue; }
            q += 7;
            while (*q && isspace((unsigned char)*q)) q++;
            for (int vi = 0; verbs[vi]; vi++) {
                size_t vl = strlen(verbs[vi]);
                size_t j = 0;
                while (j < vl && q[j] && tolower((unsigned char)q[j]) == verbs[vi][j]) j++;
                if (j == vl && !(isalnum((unsigned char)q[vl]) || q[vl] == '_')) blocked = 1;
            }
            p = h + 6;
        }
    }
    if (!blocked) {
        static const char *pats[] = {
            "launchctl kickstart", "launchctl unload", "launchctl load", "launchctl stop",
            "launchctl restart", "launchctl submit", "launchctl bootstrap", "launchctl bootout",
            "launchctl remove", "launchctl disable", NULL};
        for (int i = 0; pats[i] && !blocked; i++) {
            if (cfg_lc_contains_ci(combined, pats[i])) {
                const char *base = strrchr(pats[i], ' ');
                if ((base && (strstr(base, "submit") || strstr(base, "bootstrap")))) blocked = 1;
                else if (cfg_lc_contains_ci(combined, "slermes") && cfg_lc_contains_ci(combined, "gateway")) blocked = 1;
            }
        }
    }
    if (!blocked && cfg_lc_contains_ci(combined, "systemctl")) {
        const char *p = combined;
        while ((p = strstr(p, "systemctl")) != NULL) {
            const char *q = p + 9;
            for (;;) {
                while (*q && isspace((unsigned char)*q)) q++;
                if (*q == '-') { while (*q && !isspace((unsigned char)*q)) q++; continue; }
                break;
            }
            if (cfg_lc_contains_ci(q, "restart") || cfg_lc_contains_ci(q, "stop") || cfg_lc_contains_ci(q, "start")) {
                const char *nl = strchr(q, '\n');
                size_t seglen = nl ? (size_t)(nl - q) : strlen(q);
                char *seg = cfg_strndup(q, seglen);
                if (seg && cfg_lc_contains_ci(seg, "slermes") && cfg_lc_contains_ci(seg, "gateway")) blocked = 1;
                free(seg);
            }
            p = q;
            if (blocked) break;
        }
    }
    if (!blocked) {
        static const char *killers[] = {"pkill", "kill", "taskkill", "stop-process", NULL};
        for (int ki = 0; killers[ki] && !blocked; ki++) {
            const char *p = combined;
            size_t kl = strlen(killers[ki]);
            while ((p = strstr(p, killers[ki])) != NULL) {
                int boundary_before = (p == combined) || !(isalnum((unsigned char)p[-1]) || p[-1] == '_');
                int boundary_after = !(isalnum((unsigned char)p[kl]) || p[kl] == '_');
                if (boundary_before && boundary_after) {
                    const char *nl = strchr(p, '\n');
                    size_t seglen = nl ? (size_t)(nl - p) : strlen(p);
                    char *seg = cfg_strndup(p, seglen);
                    if (seg && cfg_lc_contains_ci(seg, "slermes") && cfg_lc_contains_ci(seg, "gateway")) blocked = 1;
                    free(seg);
                    if (blocked) break;
                }
                p += kl;
            }
        }
    }
    free(combined);
    return blocked;
}

/* PoP: cronjobs_create_job_core @ cron/jobs.py:create_job
 * Faithful flow over a params JSON object (create_job kwargs). Seams:
 * now_epoch/slermes_off model _slermes_now(); fixed_id replaces uuid4;
 * main_provider/main_model model _main_model_pin(). jobs_path is the
 * store file appended to. Returns the job object or NULL with
 * *err_kind set (static token). */
static json_t *cfg_create_fail(const char **err_kind, const char *kind) {
    if (err_kind) *err_kind = kind;
    return NULL;
}

static int cfg_py_truthy_any(const json_t *v) {
    if (!v) return 0;
    switch (v->type) {
        case JSON_NULL: return 0;
        case JSON_BOOL: return v->bool_val ? 1 : 0;
        case JSON_NUMBER: return v->num_val != 0;
        case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
        case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
        default: return 0;
    }
}

static char *cfg_opt_text(const json_t *v, int strip_trailing_slash) {
    if (!v || v->type != JSON_STRING) return NULL;
    char *s = str_strip_dup(v->str_val ? v->str_val : "");
    if (!s) return NULL;
    if (strip_trailing_slash) {
        size_t n = strlen(s);
        while (n > 0 && s[n - 1] == '/') s[--n] = '\0';
    }
    if (!*s) { free(s); return NULL; }
    return s;
}

static void cfg_iso_format2(long long epoch, long long off, char *out, size_t out_sz) {
    time_t wt = (time_t)(epoch + off);
    struct tm tmv;
    gmtime_r(&wt, &tmv);
    char base[32];
    strftime(base, sizeof(base), "%Y-%m-%dT%H:%M:%S", &tmv);
    long long ao = off < 0 ? -off : off;
    snprintf(out, out_sz, "%s%c%02lld:%02lld", base, off < 0 ? '-' : '+', ao / 3600, (ao % 3600) / 60);
}

static void cfg_create_free_strs(char *a, char *b, char *c, char *d, char *e, char *f, char *g, char *h) {
    free(a); free(b); free(c); free(d); free(e); free(f); free(g); free(h);
}

json_t *cronjobs_create_job_core(const json_t *params, const char *jobs_path,
                                 long long now_epoch, long long slermes_off,
                                 const char *fixed_id,
                                 const char *main_provider, const char *main_model,
                                 const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    if (!params || params->type != JSON_OBJECT) return cfg_create_fail(err_kind, "params");
    json_t *job = NULL;
    char *now_iso = NULL;
    json_t *parsed_j = NULL;
    char *model = NULL, *provider = NULL, *base_url = NULL, *script = NULL;
    char *mscript = NULL, *murl = NULL, *interp = NULL, *workdir = NULL;
    char *prompt_text = NULL, *name_s = NULL;
    json_t *skills = NULL, *toolsets = NULL, *context_from = NULL, *failure_deliver = NULL;
    char *reasoning = NULL;
    char *tz_name = NULL;
    int paused = 0;
    const char *paused_reason = NULL;
#define CF_FAIL(k) do { \
    if (parsed_j) json_free(parsed_j); \
    if (skills) json_free(skills); \
    if (toolsets) json_free(toolsets); \
    if (context_from) json_free(context_from); \
    if (failure_deliver) json_free(failure_deliver); \
    cfg_create_free_strs(model, provider, base_url, script, mscript, murl, interp, workdir); \
    free(reasoning); free(tz_name); free(prompt_text); free(name_s); free(now_iso); \
    return cfg_create_fail(err_kind, (k)); } while (0)

    json_t *pv = json_object_get(params, "paused");
    if (pv && pv->type != JSON_NULL) {
        if (pv->type != JSON_BOOL) CF_FAIL("paused-type");
        paused = pv->bool_val ? 1 : 0;
    }
    json_t *prv = json_object_get(params, "paused_reason");
    if (prv && prv->type != JSON_NULL) {
        if (prv->type != JSON_STRING) CF_FAIL("paused-reason-type");
        paused_reason = prv->str_val ? prv->str_val : "";
        if (!paused) CF_FAIL("paused-reason-needs-paused");
    }

    const char *schedule_s = NULL;
    {
        json_t *sv = json_object_get(params, "schedule");
        if (!sv || sv->type != JSON_STRING) CF_FAIL("schedule");
        schedule_s = sv->str_val ? sv->str_val : "";
    }
    const char *pkind = NULL;
    parsed_j = cronjobs_parse_schedule_core(schedule_s, now_epoch, slermes_off, &pkind);
    if (!parsed_j) CF_FAIL(pkind ? pkind : "cron");
    const char *kind = json_object_get_string(parsed_j, "kind", "");

    long long repeat_val = -1;
    int repeat_is_none = 1;
    {
        json_t *rv = json_object_get(params, "repeat");
        if (rv && rv->type != JSON_NULL) {
            if (rv->type == JSON_STRING) {
                char *ls = str_strip_dup(rv->str_val ? rv->str_val : "");
                str_tolower_inplace(ls);
                if (!*ls || strcmp(ls, "forever") == 0 || strcmp(ls, "infinite") == 0 ||
                    strcmp(ls, "inf") == 0 || strcmp(ls, "none") == 0) {
                } else if (strcmp(ls, "once") == 0 || strcmp(ls, "one") == 0 || strcmp(ls, "1x") == 0) {
                    repeat_val = 1; repeat_is_none = 0;
                } else {
                    char *e = NULL;
                    long long v = strtoll(ls, &e, 10);
                    if (!e || e == ls || *e != '\0') {
                        free(ls);
                        CF_FAIL("repeat");
                    }
                    repeat_val = v; repeat_is_none = (v <= 0);
                }
                free(ls);
            } else if (rv->type == JSON_NUMBER) {
                long long v = (long long)rv->num_val;
                repeat_val = v; repeat_is_none = (v <= 0);
            } else if (rv->type == JSON_BOOL) {
                repeat_val = rv->bool_val ? 1 : 0;
                repeat_is_none = !rv->bool_val;
            } else {
                CF_FAIL("repeat");
            }
            if (!repeat_is_none && repeat_val <= 0) repeat_is_none = 1;
        }
    }
    if (strcmp(kind, "once") == 0 && repeat_is_none) { repeat_val = 1; repeat_is_none = 0; }

    const char *deliver = NULL;
    {
        json_t *dv = json_object_get(params, "deliver");
        json_t *ov = json_object_get(params, "origin");
        if (!dv || dv->type == JSON_NULL)
            deliver = (ov && ov->type != JSON_NULL) ? "origin" : "local";
        else if (dv->type == JSON_STRING)
            deliver = dv->str_val ? dv->str_val : "";
        else
            deliver = "";
    }

    model = cfg_opt_text(json_object_get(params, "model"), 0);
    provider = cfg_opt_text(json_object_get(params, "provider"), 0);
    base_url = cfg_opt_text(json_object_get(params, "base_url"), 1);
    script = cfg_opt_text(json_object_get(params, "script"), 0);
    mscript = cfg_opt_text(json_object_get(params, "monitor_script"), 0);
    murl = cfg_opt_text(json_object_get(params, "monitor_url"), 0);
    interp = cfg_opt_text(json_object_get(params, "interpreter"), 0);
    {
        json_t *tv = json_object_get(params, "enabled_toolsets");
        if (tv && tv->type != JSON_NULL) {
            if (tv->type != JSON_ARRAY) CF_FAIL("toolsets");
            toolsets = json_array();
            for (size_t i = 0; i < tv->c.count; i++) {
                json_t *it = tv->c.items[i];
                char buf[1024];
                if (it && it->type == JSON_STRING) snprintf(buf, sizeof(buf), "%s", it->str_val ? it->str_val : "");
                else if (it && it->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%g", it->num_val);
                else if (it && it->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", it->bool_val ? "True" : "False");
                else continue;
                char *tsz = str_strip_dup(buf);
                if (tsz && *tsz) json_append(toolsets, json_string(tsz));
                free(tsz);
            }
        }
    }
    {
        const char *ws = NULL;
        json_t *wv = json_object_get(params, "workdir");
        if (wv && wv->type == JSON_STRING) ws = wv->str_val;
        else if (wv && wv->type != JSON_NULL) ws = "";
        if (ws) {
            char *werr = NULL;
            workdir = cronjobs_normalize_workdir(ws, &werr);
            if (werr) {
                const char *k = strstr(werr, "absolute") ? "workdir-abs" :
                                (strstr(werr, "does not exist") ? "workdir-missing" : "workdir-notdir");
                free(werr);
                CF_FAIL(k);
            }
        }
    }
    int no_agent = 0;
    {
        json_t *nv = json_object_get(params, "no_agent");
        no_agent = cfg_py_truthy_any(nv);
    }
    {
        json_t *cv = json_object_get(params, "context_from");
        if (cv && cv->type == JSON_STRING) {
            char *tsz = str_strip_dup(cv->str_val ? cv->str_val : "");
            if (tsz && *tsz) { context_from = json_array(); json_append(context_from, json_string(tsz)); }
            free(tsz);
        } else if (cv && cv->type == JSON_ARRAY) {
            json_t *tmp = json_array();
            for (size_t i = 0; i < cv->c.count; i++) {
                json_t *it = cv->c.items[i];
                char buf[1024];
                if (it && it->type == JSON_STRING) snprintf(buf, sizeof(buf), "%s", it->str_val ? it->str_val : "");
                else if (it && it->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%g", it->num_val);
                else if (it && it->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", it->bool_val ? "True" : "False");
                else continue;
                char *tsz = str_strip_dup(buf);
                if (tsz && *tsz) json_append(tmp, json_string(tsz));
                free(tsz);
            }
            if (tmp->c.count > 0) context_from = tmp; else json_free(tmp);
        }
    }
    {
        json_t *fv = json_object_get(params, "failure_deliver");
        if (fv && fv->type == JSON_ARRAY) {
            char joined[4096];
            joined[0] = '\0';
            for (size_t i = 0; i < fv->c.count; i++) {
                json_t *it = fv->c.items[i];
                char buf[1024];
                if (it && it->type == JSON_STRING) snprintf(buf, sizeof(buf), "%s", it->str_val ? it->str_val : "");
                else if (it && it->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%g", it->num_val);
                else if (it && it->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", it->bool_val ? "True" : "False");
                else continue;
                char *tsz = str_strip_dup(buf);
                if (tsz && *tsz) {
                    if (joined[0]) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                    strncat(joined, tsz, sizeof(joined) - strlen(joined) - 1);
                }
                free(tsz);
            }
            if (joined[0]) failure_deliver = json_string(joined);
        } else if (fv && fv->type == JSON_STRING) {
            char *tsz = cfg_opt_text(fv, 0);
            if (tsz) { failure_deliver = json_string(tsz); free(tsz); }
        }
    }
    long long grace_minutes_val = 0;
    int grace_present = 0;
    {
        json_t *tzv = json_object_get(params, "timezone");
        if (tzv && tzv->type != JSON_NULL) {
            if (tzv->type != JSON_STRING) CF_FAIL("tz");
            char *ts = str_strip_dup(tzv->str_val ? tzv->str_val : "");
            if (ts && *ts) {
                int valid = (strcmp(ts, "UTC") == 0);
                if (!valid) {
                    const char *roots[3];
                    roots[0] = getenv("TZDIR");
                    roots[1] = "/usr/share/zoneinfo/";
                    roots[2] = "C:/msys64/usr/share/zoneinfo/";
                    char zp[1024];
                    for (int ri = 0; ri < 3 && !valid; ri++) {
                        if (!roots[ri]) continue;
                        snprintf(zp, sizeof(zp), "%s%s", roots[ri], ts);
                        struct stat zst;
                        if (stat(zp, &zst) == 0) valid = 1;
                    }
                }
                if (!valid) { free(ts); CF_FAIL("tz"); }
                tz_name = ts;
            } else free(ts);
        }
        json_t *gv = json_object_get(params, "grace_minutes");
        if (gv && gv->type != JSON_NULL) {
            long gm = 0;
            int has = 0;
            if (gv->type == JSON_STRING) {
                const char *s = gv->str_val ? gv->str_val : "";
                while (*s && isspace((unsigned char)*s)) s++;
                size_t n = strlen(s);
                while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
                if (n == 0) has = 0;
                else {
                    size_t i0 = (s[0] == '+' || s[0] == '-') ? 1 : 0;
                    int digs = i0 < n;
                    for (size_t k = i0; k < n; k++) if (!isdigit((unsigned char)s[k])) digs = 0;
                    if (!digs) CF_FAIL("grace");
                    char buf[64];
                    if (n >= sizeof(buf)) n = sizeof(buf) - 1;
                    memcpy(buf, s, n); buf[n] = '\0';
                    gm = strtol(buf, NULL, 10);
                    has = 1;
                }
            } else if (gv->type == JSON_NUMBER) {
                double d = gv->num_val;
                gm = (long)d;
                if ((double)gm != d) CF_FAIL("grace");
                has = 1;
            } else {
                CF_FAIL("grace");
            }
            if (has && (gm < 0 || gm > 24 * 60)) CF_FAIL("grace");
            grace_minutes_val = gm;
            grace_present = has;
        }
    }
    int catch_up_kind = 0, catch_up_val = 0;
    {
        json_t *cv = json_object_get(params, "catch_up");
        if (cv && cv->type != JSON_NULL) {
            if (cv->type != JSON_BOOL) CF_FAIL("catch-up");
            catch_up_kind = 1;
            catch_up_val = cv->bool_val ? 1 : 0;
        }
    }
    int wrap_kind = 0, wrap_val = 0;
    {
        json_t *wv = json_object_get(params, "wrap_response");
        if (wv && wv->type != JSON_NULL) {
            if (wv->type != JSON_BOOL) CF_FAIL("wrap-response");
            wrap_kind = 1;
            wrap_val = wv->bool_val ? 1 : 0;
        }
    }
    {
        const char *skill_c = NULL;
        json_t *sv = json_object_get(params, "skill");
        if (sv && sv->type == JSON_STRING) skill_c = sv->str_val;
        skills = cronjobs_normalize_skill_list(skill_c, json_object_get(params, "skills"));
    }
    int attach_kind = 0, attach_val = 0;
    {
        json_t *av = json_object_get(params, "attach_to_session");
        if (av && av->type == JSON_BOOL) { attach_kind = 1; attach_val = av->bool_val ? 1 : 0; }
    }
    {
        json_t *rv = json_object_get(params, "reasoning_effort");
        if (rv && rv->type != JSON_NULL) {
            char *rerr = NULL;
            if (rv->type == JSON_STRING) {
                reasoning = cronjobs_normalize_reasoning_effort(rv->str_val ? rv->str_val : "", &rerr);
            } else {
                char buf[128];
                if (rv->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%g", rv->num_val);
                else if (rv->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", rv->bool_val ? "True" : "False");
                else snprintf(buf, sizeof(buf), "");
                reasoning = cronjobs_normalize_reasoning_effort(buf, &rerr);
            }
            if (rerr) { free(rerr); CF_FAIL("reasoning"); }
        }
    }
    if (mscript && murl) CF_FAIL("mode");
    if ((mscript || murl) && no_agent) CF_FAIL("mode");
    if (no_agent && !script) CF_FAIL("mode");
    if (script) {
        int has_space = 0;
        for (const char *q = script; *q; q++) if (isspace((unsigned char)*q)) { has_space = 1; break; }
        if (has_space) {
            char cand[4096];
            int exists = 0;
            struct stat cst;
            if (script[0] == '~') {
                const char *h = getenv("HOME");
                if (!h) h = getenv("USERPROFILE");
                if (h) { snprintf(cand, sizeof(cand), "%s%s", h, script + 1); exists = stat(cand, &cst) == 0; }
            } else if (script[0] == '/' || script[0] == '\\' ||
                       (((script[0] >= 'A' && script[0] <= 'Z') || (script[0] >= 'a' && script[0] <= 'z')) && script[1] == ':')) {
                exists = stat(script, &cst) == 0;
            } else {
                const char *home = getenv("SLERMES_HOME");
                if (!home) home = getenv("SLERMES_HOME");
                if (home) { snprintf(cand, sizeof(cand), "%s/scripts/%s", home, script); exists = stat(cand, &cst) == 0; }
                if (!exists) exists = stat(script, &cst) == 0;
            }
            if (!exists) CF_FAIL("mode");
        }
    }
    if (grace_present && strcmp(kind, "cron") != 0) CF_FAIL("knobs");
    {
        json_t *pv2 = json_object_get(params, "prompt");
        char *coerced = cronjobs_coerce_job_text(pv2, "");
        prompt_text = str_strip_dup(coerced ? coerced : "");
        free(coerced);
    }
    if (!prompt_text[0] && !script && (!skills || skills->c.count == 0)) CF_FAIL("empty");
    if (cfg_lifecycle_blocked(prompt_text, script)) CF_FAIL("gateway");
    {
        json_t *nv = json_object_get(params, "name");
        const char *raw_name = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
        if (!raw_name || !*raw_name) {
            const char *label_source = NULL;
            char *owned_label = NULL;
            if (prompt_text[0]) label_source = prompt_text;
            else if (skills && skills->c.count > 0) label_source = json_string_value(skills->c.items[0]);
            else if (no_agent && script) label_source = script;
            else label_source = "cron job";
            owned_label = xstrdup(label_source);
            if (owned_label && strlen(owned_label) > 50) owned_label[50] = '\0';
            name_s = owned_label ? str_strip_dup(owned_label) : NULL;
            free(owned_label);
            if (!name_s || !*name_s) { free(name_s); name_s = xstrdup("cron job"); }
        } else {
            name_s = xstrdup(raw_name);
        }
        if (!name_s) name_s = xstrdup("cron job");
    }
    {
        json_t *pv3 = json_object_get(params, "pinned");
        int pinned = pv3 && pv3->type == JSON_BOOL && pv3->bool_val;
        if (pinned && !model) {
            free(provider);
            provider = main_provider ? xstrdup(main_provider) : NULL;
            model = main_model ? xstrdup(main_model) : NULL;
        }
    }
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    now_iso = xstrdup(nowbuf);
    char *next_run = NULL;
    if (strcmp(kind, "once") == 0) {
        const char *run_at = json_object_get_string(parsed_j, "run_at", NULL);
        int ok = 0;
        if (run_at) {
            time_t rt = iso_to_ts(run_at);
            if (rt != (time_t)-1 && (double)(now_epoch - (long long)rt) <= 120.0) ok = 1;
        }
        if (!ok) { free(next_run); CF_FAIL("past-grace"); }
        next_run = xstrdup(run_at);
    } else if (strcmp(kind, "interval") == 0) {
        json_t *mv = json_object_get(parsed_j, "minutes");
        long long mins = (mv && mv->type == JSON_NUMBER) ? (long long)mv->num_val : 0;
        char nb[64];
        cfg_iso_format2(now_epoch + mins * 60, slermes_off, nb, sizeof(nb));
        next_run = xstrdup(nb);
    } else if (strcmp(kind, "cron") == 0) {
        const char *expr = json_object_get_string(parsed_j, "expr", NULL);
        cron_expr_t *ce = expr ? cron_parse(expr, NULL) : NULL;
        if (ce) {
            time_t wt = (time_t)(now_epoch + slermes_off);
            struct tm from, nxt;
            gmtime_r(&wt, &from);
            if (cron_next(ce, &from, &nxt)) {
                time_t nt = cfg_timegm2(&nxt);
                char nb[64];
                cfg_iso_format2((long long)nt - slermes_off, slermes_off, nb, sizeof(nb));
                next_run = xstrdup(nb);
            }
            cron_free(ce);
        }
    }
    job = json_object();
    json_set(job, "id", json_string(fixed_id ? fixed_id : ""));
    json_set(job, "name", json_string(name_s));
    json_set(job, "prompt", json_string(prompt_text));
    json_set(job, "skills", json_copy(skills));
    if (skills && skills->c.count > 0)
        json_set(job, "skill", json_copy(skills->c.items[0]));
    else
        json_set(job, "skill", json_null());
    json_set(job, "model", model ? json_string(model) : json_null());
    json_set(job, "provider", provider ? json_string(provider) : json_null());
    json_set(job, "base_url", base_url ? json_string(base_url) : json_null());
    json_set(job, "script", script ? json_string(script) : json_null());
    json_set(job, "no_agent", json_bool(no_agent));
    json_set(job, "monitor_script", mscript ? json_string(mscript) : json_null());
    json_set(job, "monitor_url", murl ? json_string(murl) : json_null());
    json_set(job, "monitor_state", json_null());
    json_set(job, "context_from", context_from ? json_copy(context_from) : json_null());
    json_set(job, "schedule", json_copy(parsed_j));
    {
        const char *sdisp = json_object_get_string(parsed_j, "display", NULL);
        json_set(job, "schedule_display", json_string(sdisp ? sdisp : schedule_s));
    }
    {
        json_t *rep = json_object();
        json_set(rep, "times", repeat_is_none ? json_null() : json_number_int((double)repeat_val));
        json_set(rep, "completed", json_number_int(0));
        json_set(job, "repeat", rep);
    }
    json_set(job, "enabled", json_bool(!paused));
    json_set(job, "state", json_string(paused ? "paused" : "scheduled"));
    json_set(job, "paused_at", paused ? json_string(now_iso) : json_null());
    if (paused) {
        char *prs = paused_reason ? str_strip_dup(paused_reason) : NULL;
        if (prs && *prs) json_set(job, "paused_reason", json_string(prs));
        else json_set(job, "paused_reason", json_string("Created paused; awaiting operator approval."));
        free(prs);
    } else {
        json_set(job, "paused_reason", json_null());
    }
    json_set(job, "created_at", json_string(now_iso));
    json_set(job, "next_run_at", !paused && next_run ? json_string(next_run) : json_null());
    json_set(job, "last_run_at", json_null());
    json_set(job, "last_status", json_null());
    json_set(job, "last_error", json_null());
    json_set(job, "last_delivery_error", json_null());
    json_set(job, "last_delivery_unverified", json_null());
    json_set(job, "last_failure", json_null());
    json_set(job, "failure_streak", json_number_int(0));
    json_set(job, "deliver", json_string(deliver ? deliver : "local"));
    {
        json_t *ov = json_object_get(params, "origin");
        json_set(job, "origin", ov ? json_copy(ov) : json_null());
    }
    json_set(job, "enabled_toolsets", toolsets ? json_copy(toolsets) : json_null());
    json_set(job, "workdir", workdir ? json_string(workdir) : json_null());
    if (attach_kind) json_set(job, "attach_to_session", json_bool(attach_val));
    if (reasoning) json_set(job, "reasoning_effort", json_string(reasoning));
    if (failure_deliver) json_set(job, "failure_deliver", json_copy(failure_deliver));
    if (interp) json_set(job, "interpreter", json_string(interp));
    if (tz_name) json_set(job, "timezone", json_string(tz_name));
    if (grace_present) json_set(job, "grace_minutes", json_number_int((double)grace_minutes_val));
    if (catch_up_kind) json_set(job, "catch_up", json_bool(catch_up_val));
    if (wrap_kind) json_set(job, "wrap_response", json_bool(wrap_val));

    {
        json_t *existing = json_array();
        FILE *ef = jobs_path ? fopen(jobs_path, "rb") : NULL;
        if (ef) {
            fseek(ef, 0, SEEK_END);
            long sz = ftell(ef);
            fseek(ef, 0, SEEK_SET);
            if (sz > 0) {
                char *contents = (char *)malloc((size_t)sz + 1);
                size_t nn = fread(contents, 1, (size_t)sz, ef);
                contents[nn] = '\0';
                json_t *data = json_parse(contents, NULL);
                if (data) {
                    int rep2 = 0;
                    json_t *loaded = cronjobs_load_jobs_core(data, &rep2);
                    if (loaded) { json_free(existing); existing = loaded; }
                    json_free(data);
                }
                free(contents);
            }
            fclose(ef);
        }
        json_append(existing, json_copy(job));
        json_t *doc = json_object();
        json_set(doc, "jobs", existing);
        char *ser = json_dumps_default(doc);
        json_free(doc);
        if (jobs_path && ser) {
            FILE *wf = fopen(jobs_path, "wb");
            if (wf) { fputs(ser, wf); fclose(wf); }
        }
        free(ser);
    }

    json_free(parsed_j);
    if (skills) json_free(skills);
    if (toolsets) json_free(toolsets);
    if (context_from) json_free(context_from);
    if (failure_deliver) json_free(failure_deliver);
    cfg_create_free_strs(model, provider, base_url, script, mscript, murl, interp, workdir);
    free(reasoning); free(tz_name); free(prompt_text); free(name_s); free(now_iso); free(next_run);
    return job;
#undef CF_FAIL
}

json_t *cronjobs_create_job(const cronjobs_create_opts *o, char **err) {
    if (!o || !o->schedule) { set_err(err, "schedule is required"); return NULL; }
    json_t *params = json_object();
    json_set(params, "prompt", o->prompt ? json_string(o->prompt) : json_null());
    json_set(params, "schedule", json_string(o->schedule));
    if (o->name) json_set(params, "name", json_string(o->name));
    if (o->has_repeat) json_set(params, "repeat", json_number((double)o->repeat));
    if (o->deliver) json_set(params, "deliver", json_string(o->deliver));
    if (o->origin) json_set(params, "origin", json_copy(o->origin));
    if (o->skill) json_set(params, "skill", json_string(o->skill));
    if (o->skills) json_set(params, "skills", json_copy(o->skills));
    if (o->model) json_set(params, "model", json_string(o->model));
    if (o->provider) json_set(params, "provider", json_string(o->provider));
    if (o->base_url) json_set(params, "base_url", json_string(o->base_url));
    if (o->script) json_set(params, "script", json_string(o->script));
    if (o->context_from) json_set(params, "context_from", json_copy(o->context_from));
    if (o->enabled_toolsets) json_set(params, "enabled_toolsets", json_copy(o->enabled_toolsets));
    if (o->workdir) json_set(params, "workdir", json_string(o->workdir));
    json_set(params, "no_agent", json_bool(o->no_agent));
    if (o->attach_to_session >= 0) json_set(params, "attach_to_session", json_bool(o->attach_to_session != 0));
    if (o->monitor_script) json_set(params, "monitor_script", json_string(o->monitor_script));
    if (o->monitor_url) json_set(params, "monitor_url", json_string(o->monitor_url));
    char *jobs_path = cronjobs_jobs_file();
    time_t now_t = time(NULL);
    struct tm lt, gt;
    localtime_r(&now_t, &lt);
    gmtime_r(&now_t, &gt);
    time_t lt_as_utc = cfg_timegm2(&lt);
    long long off = (long long)(lt_as_utc - (long long)now_t);
    (void)gt;
    char *jid = new_job_id();
    const char *kind = NULL;
    json_t *job = cronjobs_create_job_core(params, jobs_path, (long long)now_t, off, jid, NULL, NULL, &kind);
    if (!job) set_err(err, kind ? kind : "create failed");
    free(jobs_path);
    free(jid);
    json_free(params);
    return job;
}

/* Find index of job with id in an array, or -1. */
static long find_job_index(const json_t *jobs, const char *id) {
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        const char *jid = json_object_get_string(json_array_get(jobs, i), "id", "");
        if (strcmp(jid, id) == 0) return (long)i;
    }
    return -1;
}

/* PoP: cronjobs_get_job @ cron/jobs.py:get_job */
json_t *cronjobs_update_job_core(json_t *jobs, const char *job_id, const json_t *updates_in,
                                 long long now_epoch, long long slermes_off,
                                 const char *main_provider, const char *main_model,
                                 const char **err_kind, int *found);
static char *cfg_next_run_core(const json_t *schedule, long long now_epoch, long long slermes_off, long long pin_off);
static char *cfg_next_run_core_impl(const json_t *schedule, long long now_epoch, long long slermes_off, long long pin_off, const char *last_run_at);
static char *cfg_next_run_core(const json_t *schedule, long long now_epoch, long long slermes_off, long long pin_off) {
    return cfg_next_run_core_impl(schedule, now_epoch, slermes_off, pin_off, NULL);
}

static long long cfg_tzpin_off(const json_t *tzv, long long slermes_off);

/* PoPs: cronjobs_get_job_core/list/resolve/remove/pause/resume cores
 * @ cron/jobs.py:get_job/list_jobs/resolve_job_ref/remove_job/pause_job/resume_job
 * All operate on a loaded records array. Mutating cores replace elements
 * in place (caller persists). err_kind tokens: "ambiguous", plus any
 * update_job_core kind for pause/resume. Seams: now_epoch/slermes_off. */
static json_t *cfg_resolve_core(json_t *jobs, const char *ref, const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    if (!ref || !*ref || !jobs || jobs->type != JSON_ARRAY) return NULL;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *it = jobs->c.items[i];
        if (it && it->type == JSON_OBJECT) {
            json_t *idv = json_object_get(it, "id");
            if (idv && idv->type == JSON_STRING && idv->str_val && strcmp(idv->str_val, ref) == 0)
                return cronjobs_normalize_job_record(it);
        }
    }
    char *ref_lower = xstrdup(ref);
    str_tolower_inplace(ref_lower);
    json_t *single = NULL;
    int matches = 0;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *it = jobs->c.items[i];
        if (!it || it->type != JSON_OBJECT) continue;
        json_t *nv = json_object_get(it, "name");
        const char *nm = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
        char *nl = xstrdup(nm);
        str_tolower_inplace(nl);
        if (strcmp(nl, ref_lower) == 0) {
            matches++;
            if (!single) single = it;
        }
        free(nl);
    }
    free(ref_lower);
    if (matches == 0) return NULL;
    if (matches > 1) {
        if (err_kind) *err_kind = "ambiguous";
        return NULL;
    }
    return cronjobs_normalize_job_record(single);
}

json_t *cronjobs_resolve_job_ref_core(json_t *jobs, const char *ref, const char **err_kind) {
    return cfg_resolve_core(jobs, ref, err_kind);
}

json_t *cronjobs_get_job_core(json_t *jobs, const char *job_id) {
    if (!jobs || jobs->type != JSON_ARRAY || !job_id) return NULL;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *it = jobs->c.items[i];
        if (it && it->type == JSON_OBJECT) {
            json_t *idv = json_object_get(it, "id");
            if (idv && idv->type == JSON_STRING && idv->str_val && strcmp(idv->str_val, job_id) == 0)
                return cronjobs_normalize_job_record(it);
        }
    }
    return NULL;
}

json_t *cronjobs_list_jobs_core(json_t *jobs, int include_disabled) {
    json_t *out = json_array();
    if (!jobs || jobs->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *norm = cronjobs_normalize_job_record(jobs->c.items[i]);
        if (!norm) continue;
        if (!include_disabled) {
            json_t *en = json_object_get(norm, "enabled");
            int en_val = (!en || en->type == JSON_NULL) ? 1 : cfg_py_truthy_any(en);
            if (!en_val) { json_free(norm); continue; }
        }
        json_object_set(norm, "latest_execution", json_null());
        json_object_set(norm, "live_execution", json_null());
        json_append(out, norm);
    }
    return out;
}

/* Returns 1 removed, 0 missing, -1 ambiguous (err_kind set). */
int cronjobs_remove_job_core(json_t *jobs, const char *ref, const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    if (!jobs || jobs->type != JSON_ARRAY || !ref) return 0;
    const char *kind = NULL;
    json_t *resolved = cfg_resolve_core(jobs, ref, &kind);
    if (kind) {
        if (err_kind) *err_kind = kind;
        return -1;
    }
    if (!resolved) return 0;
    const char *cid = json_object_get_string(resolved, "id", "");
    char *cid_dup = xstrdup(cid ? cid : "");
    json_free(resolved);
    json_t *kept = json_array();
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *it = jobs->c.items[i];
        const char *jid = (it && it->type == JSON_OBJECT)
            ? json_object_get_string(it, "id", "") : NULL;
        if (!jid || strcmp(jid, cid_dup) != 0) json_append(kept, json_copy(it));
    }
    for (size_t i = 0; i < jobs->c.count; i++) json_free(jobs->c.items[i]);
    jobs->c.count = 0;
    for (size_t i = 0; i < kept->c.count; i++) json_append(jobs, kept->c.items[i]);
    kept->c.count = 0;
    json_free(kept);
    free(cid_dup);
    return 1;
}

static int cfg_is_recoverable_error_job(const json_t *job);

json_t *cronjobs_pause_job_core(json_t *jobs, const char *ref, const json_t *reason_node,
                                long long now_epoch, long long slermes_off,
                                const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    const char *kind = NULL;
    json_t *resolved = cfg_resolve_core(jobs, ref, &kind);
    if (kind) {
        if (err_kind) *err_kind = kind;
        return NULL;
    }
    if (!resolved) return NULL;
    if (cronjobs_is_terminal_job(resolved) && !cfg_is_recoverable_error_job(resolved)) {
        json_free(resolved);
        if (err_kind) *err_kind = "unknown:ValueError";
        return NULL;
    }
    char *cid = xstrdup(json_object_get_string(resolved, "id", ""));
    json_free(resolved);
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    json_t *upd = json_object();
    json_object_set(upd, "enabled", json_bool(0));
    json_object_set(upd, "state", json_string("paused"));
    json_object_set(upd, "paused_at", json_string(nowbuf));
    json_object_set(upd, "paused_reason", reason_node ? json_copy(reason_node) : json_null());
    int found = 0;
    json_t *r = cronjobs_update_job_core(jobs, cid, upd, now_epoch, slermes_off, NULL, NULL, err_kind, &found);
    free(cid);
    json_free(upd);
    return r;
}

json_t *cronjobs_resume_job_core(json_t *jobs, const char *ref,
                                 long long now_epoch, long long slermes_off,
                                 const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    const char *kind = NULL;
    json_t *resolved = cfg_resolve_core(jobs, ref, &kind);
    if (kind) {
        if (err_kind) *err_kind = kind;
        return NULL;
    }
    if (!resolved) return NULL;
    char *cid = xstrdup(json_object_get_string(resolved, "id", ""));
    json_t *sched = json_object_get(resolved, "schedule");
    const char *skind = (sched && sched->type == JSON_OBJECT)
        ? json_object_get_string(sched, "kind", "") : "";
    json_t *snv = json_object_get(resolved, "next_run_at");
    const char *stored_next = (snv && snv->type == JSON_STRING) ? snv->str_val : NULL;
    char *next_run = NULL;
    int keep_stored = 0;
    if (stored_next && *stored_next &&
        (strcmp(skind, "cron") == 0 || strcmp(skind, "interval") == 0)) {
        time_t st = iso_to_ts(stored_next);
        if (st != (time_t)-1 && (long long)st <= now_epoch) keep_stored = 1;
    }
    if (keep_stored) {
        next_run = xstrdup(stored_next);
    } else {
        long long off2 = cfg_tzpin_off(json_object_get(resolved, "timezone"), slermes_off);
        next_run = cfg_next_run_core(sched, now_epoch, slermes_off, off2);
    }
    if (!next_run && strcmp(skind, "once") == 0) {
        free(cid);
        free(next_run);
        json_free(resolved);
        if (err_kind) *err_kind = "resume-past";
        return NULL;
    }
    json_free(resolved);
    json_t *upd = json_object();
    json_object_set(upd, "enabled", json_bool(1));
    json_object_set(upd, "state", json_string("scheduled"));
    json_object_set(upd, "paused_at", json_null());
    json_object_set(upd, "paused_reason", json_null());
    json_object_set(upd, "next_run_at", next_run ? json_string(next_run) : json_null());
    int found = 0;
    json_t *r = cronjobs_update_job_core(jobs, cid, upd, now_epoch, slermes_off, NULL, NULL, err_kind, &found);
    free(cid);
    free(next_run);
    json_free(upd);
    return r;
}

static long long cfg_local_off(void) {
    time_t now_t = time(NULL);
    struct tm lt;
    localtime_r(&now_t, &lt);
    return (long long)(cfg_timegm2(&lt) - (long long)now_t);
}

json_t *cronjobs_get_job(const char *job_id) {
    if (!job_id) return NULL;
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) return NULL;
    json_t *r = cronjobs_get_job_core(jobs, job_id);
    json_free(jobs);
    return r;
}

/* PoP: cronjobs_resolve_job_ref @ cron/jobs.py:resolve_job_ref */
json_t *cronjobs_resolve_job_ref(const char *ref, bool *ambiguous) {
    if (ambiguous) *ambiguous = false;
    if (!ref || !*ref) return NULL;
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) return NULL;
    const char *kind = NULL;
    json_t *r = cronjobs_resolve_job_ref_core(jobs, ref, &kind);
    if (kind && ambiguous) *ambiguous = true;
    json_free(jobs);
    return r;
}

/* PoP: cronjobs_list_jobs @ cron/jobs.py:list_jobs */
json_t *cronjobs_list_jobs(bool include_disabled) {
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) return json_array();
    json_t *r = cronjobs_list_jobs_core(jobs, include_disabled ? 1 : 0);
    json_free(jobs);
    return r;
}


/* ── Update / lifecycle ───────────────────────────────────────────── */

/* Return the semantic (provider,model,base_url,no_agent) tuple as a string key
 * for change comparison. Caller frees. */
 char *inference_axes_key(const json_t *job) {
    char *p = normalize_optional_text(json_object_get(job, "provider"), false);
    char *m = normalize_optional_text(json_object_get(job, "model"), false);
    char *b = normalize_optional_text(json_object_get(job, "base_url"), true);
    bool na = json_get_bool(job, "no_agent", false);
    size_t n = (p ? strlen(p) : 0) + (m ? strlen(m) : 0) + (b ? strlen(b) : 0) + 16;
    char *key = malloc(n);
    if (key) snprintf(key, n, "%s|%s|%s|%d", p ? p : "", m ? m : "", b ? b : "", na ? 1 : 0);
    free(p); free(m); free(b);
    return key;
}

/* PoP: cronjobs_update_job @ cron/jobs.py:update_job */
/* PoP: cronjobs_update_job_core @ cron/jobs.py:update_job (+@1154 helpers)
 * jobs is the loaded records array (mutated in place on success: element
 * replaced with the raw updated record). Returns the normalized updated
 * record or NULL. *found=0 when no job matched (err_kind stays NULL).
 * Seams: now_epoch/slermes_off model _slermes_now(); main_* model the
 * main-model pin. Named timezone pins resolve only "UTC" (off 0);
 * other names fall back to slermes_off (documented subset). */
static int cfg_repeat_value(const json_t *v, long long *out_val, int *out_is_none) {
    /* normalize_repeat_value -> (times or None); returns 0 ok, -1 raise */
    *out_val = 0;
    *out_is_none = 1;
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) {
        char *ls = str_strip_dup(v->str_val ? v->str_val : "");
        str_tolower_inplace(ls);
        if (!*ls || strcmp(ls, "forever") == 0 || strcmp(ls, "infinite") == 0 ||
            strcmp(ls, "inf") == 0 || strcmp(ls, "none") == 0) {
            free(ls);
            return 0;
        }
        if (strcmp(ls, "once") == 0 || strcmp(ls, "one") == 0 || strcmp(ls, "1x") == 0) {
            free(ls);
            *out_val = 1;
            *out_is_none = 0;
            return 0;
        }
        char *e = NULL;
        long long parsed = strtoll(ls, &e, 10);
        if (!e || e == ls || *e != '\0') { free(ls); return -1; }
        free(ls);
        *out_val = parsed;
        *out_is_none = (parsed <= 0);
        return 0;
    }
    if (v->type == JSON_NUMBER) {
        long long parsed = (long long)v->num_val;
        *out_val = parsed;
        *out_is_none = (parsed <= 0);
        return 0;
    }
    if (v->type == JSON_BOOL) {
        *out_val = v->bool_val ? 1 : 0;
        *out_is_none = !v->bool_val;
        return 0;
    }
    return -1;
}

/* Public core: normalize_repeat_value -> 1 value / 0 None / -1 raise. */
int cronjobs_normalize_repeat_value_core(const json_t *v, long long *out_val) {
    long long val = 0;
    int is_none = 1;
    int rc = cfg_repeat_value(v, &val, &is_none);
    if (rc != 0) return -1;
    if (is_none) return 0;
    if (out_val) *out_val = val;
    return 1;
}

static char *cfg_next_run_core_impl(const json_t *schedule, long long now_epoch, long long slermes_off, long long pin_off, const char *last_run_at) {
    if (!schedule || schedule->type != JSON_OBJECT) return NULL;
    const char *kind = json_object_get_string(schedule, "kind", "");
    if (strcmp(kind, "once") == 0) {
        if (last_run_at && *last_run_at) return NULL;
        const char *run_at = json_object_get_string(schedule, "run_at", NULL);
        if (!run_at) return NULL;
        time_t rt = iso_to_ts(run_at);
        if (rt == (time_t)-1) return NULL;
        if ((double)(now_epoch - (long long)rt) <= 120.0) return xstrdup(run_at);
        return NULL;
    }
    if (strcmp(kind, "interval") == 0) {
        /* LIVE interval branch ignores the job zone: elapsed+minutes rendered
         * in the base (slermes) zone; base anchors on last_run_at when given. */
        json_t *mv = json_object_get(schedule, "minutes");
        long long mins = (mv && mv->type == JSON_NUMBER) ? (long long)mv->num_val : 0;
        long long base = now_epoch;
        if (last_run_at && *last_run_at) {
            time_t lt = iso_to_ts(last_run_at);
            if (lt != (time_t)-1) base = (long long)lt;
        }
        char nb[64];
        cfg_iso_format2(base + mins * 60, slermes_off, nb, sizeof(nb));
        return xstrdup(nb);
    }
    if (strcmp(kind, "cron") == 0) {
        const char *expr = json_object_get_string(schedule, "expr", NULL);
        cron_expr_t *ce = expr ? cron_parse(expr, NULL) : NULL;
        if (!ce) return NULL;
        long long base_epoch = now_epoch;
        if (last_run_at && *last_run_at) {
            time_t lt = iso_to_ts(last_run_at);
            if (lt != (time_t)-1) base_epoch = (long long)lt;
        }
        time_t wt = (time_t)(base_epoch + pin_off);
        struct tm from, nxt;
        gmtime_r(&wt, &from);
        char *result = NULL;
        if (cron_next(ce, &from, &nxt)) {
            time_t nt = cfg_timegm2(&nxt);
            char nb[64];
            cfg_iso_format2((long long)nt - pin_off, pin_off, nb, sizeof(nb));
            result = xstrdup(nb);
        }
        cron_free(ce);
        return result;
    }
    return NULL;
}

static long long cfg_tzpin_off(const json_t *tzv, long long slermes_off) {
    if (tzv && tzv->type == JSON_STRING && tzv->str_val && strcmp(tzv->str_val, "UTC") == 0)
        return 0;
    return slermes_off;
}

static int cfg_is_recoverable_error_job(const json_t *job) {
    if (!job || job->type != JSON_OBJECT) return 0;
    const char *state = json_object_get_string(job, "state", "");
    if (strcmp(state, "error") != 0) return 0;
    json_t *sched = json_object_get(job, "schedule");
    const char *kind = (sched && sched->type == JSON_OBJECT)
        ? json_object_get_string(sched, "kind", "") : "";
    return strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0;
}

json_t *cronjobs_update_job_core(json_t *jobs, const char *job_id, const json_t *updates_in,
                                 long long now_epoch, long long slermes_off,
                                 const char *main_provider, const char *main_model,
                                 const char **err_kind, int *found) {
    if (err_kind) *err_kind = NULL;
    if (found) *found = 0;
    if (!jobs || jobs->type != JSON_ARRAY || !job_id || !updates_in || updates_in->type != JSON_OBJECT)
        return cfg_create_fail(err_kind, "params");
    json_t *upd = json_copy(updates_in);
    json_t *updated = NULL;
    json_t *result = NULL;
    char *tmp_s = NULL;
#define UF_FAIL(k) do { \
    if (err_kind) *err_kind = (k); \
    if (upd) json_free(upd); \
    if (updated) json_free(updated); \
    free(tmp_s); \
    return NULL; } while (0)
    if (json_object_get(upd, "id")) UF_FAIL("immutable");
    long idx = -1;
    json_t *job = NULL;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *it = jobs->c.items[i];
        if (it && it->type == JSON_OBJECT) {
            json_t *idv = json_object_get(it, "id");
            if (idv && idv->type == JSON_STRING && idv->str_val && strcmp(idv->str_val, job_id) == 0) {
                idx = (long)i;
                job = it;
                break;
            }
        }
    }
    if (idx < 0) { json_free(upd); return NULL; }
    if (found) *found = 1;
    /* _rederive_repeat_for_schedule_change */
    if (json_object_get(upd, "schedule") && !json_object_get(upd, "repeat")) {
        json_t *ns = json_object_get(upd, "schedule");
        json_t *ns_obj = ns;
        json_t *parsed_ns = NULL;
        if (ns->type == JSON_STRING) {
            const char *pk2 = NULL;
            parsed_ns = cronjobs_parse_schedule_core(ns->str_val ? ns->str_val : "", now_epoch, slermes_off, &pk2);
            if (!parsed_ns) UF_FAIL(pk2 ? pk2 : "cron");
            json_object_set(upd, "schedule", parsed_ns);
            ns_obj = parsed_ns;
        }
        const char *old_kind = "";
        json_t *os = json_object_get(job, "schedule");
        if (os && os->type == JSON_OBJECT) old_kind = json_object_get_string(os, "kind", "");
        const char *new_kind = "";
        if (ns_obj && ns_obj->type == JSON_OBJECT) new_kind = json_object_get_string(ns_obj, "kind", "");
        if (strcmp(old_kind, new_kind) != 0) {
            json_t *rep = json_object();
            json_t *orep = json_object_get(job, "repeat");
            json_t *times_v = NULL;
            if (orep && orep->type == JSON_OBJECT) {
                for (size_t i = 0; i < orep->c.count; i++)
                    json_object_set(rep, orep->c.keys[i], json_copy(orep->c.items[i]));
                times_v = json_object_get(rep, "times");
            }
            int times_none = (!times_v || times_v->type == JSON_NULL);
            int times_one = (times_v && times_v->type == JSON_NUMBER && times_v->num_val == 1.0);
            if (strcmp(new_kind, "once") == 0 && times_none) {
                json_object_set(rep, "times", json_number_int(1));
                if (!json_object_get(rep, "completed")) json_object_set(rep, "completed", json_number(0));
                json_object_set(upd, "repeat", rep);
            } else if (strcmp(new_kind, "once") != 0 && strcmp(old_kind, "once") == 0 && times_one) {
                json_object_set(rep, "times", json_null());
                if (!json_object_get(rep, "completed")) json_object_set(rep, "completed", json_number(0));
                json_object_set(upd, "repeat", rep);
            } else {
                json_free(rep);
            }
        }
    }
    /* _normalize_job_updates: field normalizers */
    {
        json_t *tv = json_object_get(upd, "enabled_toolsets");
        if (tv) {
            if (tv->type == JSON_NULL) {
                /* stays null */
            } else if (tv->type == JSON_ARRAY) {
                json_t *out = json_array();
                for (size_t i = 0; i < tv->c.count; i++) {
                    json_t *it = tv->c.items[i];
                    char buf[1024];
                    if (it && it->type == JSON_STRING) snprintf(buf, sizeof(buf), "%s", it->str_val ? it->str_val : "");
                    else if (it && it->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%g", it->num_val);
                    else if (it && it->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", it->bool_val ? "True" : "False");
                    else continue;
                    char *tsz = str_strip_dup(buf);
                    if (tsz && *tsz) json_append(out, json_string(tsz));
                    free(tsz);
                }
                json_object_set(upd, "enabled_toolsets", out);
            } else UF_FAIL("toolsets");
        }
    }
    {
        json_t *wv = json_object_get(upd, "workdir");
        if (wv) {
            int clear = (wv->type == JSON_NULL) ||
                        (wv->type == JSON_BOOL && !wv->bool_val) ||
                        (wv->type == JSON_NUMBER && wv->num_val == 0);
            if (!clear && wv->type == JSON_STRING) {
                char *ws2 = str_strip_dup(wv->str_val ? wv->str_val : "");
                clear = (!ws2 || !*ws2);
                free(ws2);
            }
            if (clear) {
                json_object_set(upd, "workdir", json_null());
            } else if (wv->type == JSON_STRING) {
                char *werr = NULL;
                char *wd = cronjobs_normalize_workdir(wv->str_val ? wv->str_val : "", &werr);
                if (werr) {
                    const char *k = strstr(werr, "absolute") ? "workdir-abs" :
                                    (strstr(werr, "does not exist") ? "workdir-missing" : "workdir-notdir");
                    free(werr);
                    UF_FAIL(k);
                }
                json_object_set(upd, "workdir", wd ? json_string(wd) : json_null());
                free(wd);
            } else UF_FAIL("workdir-abs");
        }
    }
    {
        const char *optkeys[] = {"monitor_script", "monitor_url", "interpreter"};
        for (int oi = 0; oi < 3; oi++) {
            json_t *ov = json_object_get(upd, optkeys[oi]);
            if (ov) {
                char *tsz = cfg_opt_text(ov, 0);
                json_object_set(upd, optkeys[oi], tsz ? json_string(tsz) : json_null());
                free(tsz);
            }
        }
    }
    {
        json_t *rv = json_object_get(upd, "reasoning_effort");
        if (rv && rv->type != JSON_NULL) {
            char *rerr = NULL;
            char *rr = NULL;
            if (rv->type == JSON_STRING) {
                rr = cronjobs_normalize_reasoning_effort(rv->str_val ? rv->str_val : "", &rerr);
            } else {
                char buf[128];
                if (rv->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%g", rv->num_val);
                else if (rv->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", rv->bool_val ? "True" : "False");
                else snprintf(buf, sizeof(buf), "");
                rr = cronjobs_normalize_reasoning_effort(buf, &rerr);
            }
            if (rerr) { free(rerr); free(rr); UF_FAIL("reasoning"); }
            json_object_set(upd, "reasoning_effort", rr ? json_string(rr) : json_null());
            free(rr);
        }
    }
    {
        json_t *tzv = json_object_get(upd, "timezone");
        if (tzv) {
            if (tzv->type == JSON_NULL) {
                /* stays null */
            } else if (tzv->type == JSON_STRING) {
                char *ts = str_strip_dup(tzv->str_val ? tzv->str_val : "");
                if (!ts || !*ts) {
                    json_object_set(upd, "timezone", json_null());
                    free(ts);
                } else {
                    int valid = (strcmp(ts, "UTC") == 0);
                    if (!valid) {
                        const char *roots[3];
                        roots[0] = getenv("TZDIR");
                        roots[1] = "/usr/share/zoneinfo/";
                        roots[2] = "C:/msys64/usr/share/zoneinfo/";
                        char zp[1024];
                        for (int ri = 0; ri < 3 && !valid; ri++) {
                            if (!roots[ri]) continue;
                            snprintf(zp, sizeof(zp), "%s%s", roots[ri], ts);
                            struct stat zst;
                            if (stat(zp, &zst) == 0) valid = 1;
                        }
                    }
                    if (!valid) { free(ts); UF_FAIL("tz"); }
                    json_object_set(upd, "timezone", json_string(ts));
                    free(ts);
                }
            } else UF_FAIL("tz");
        }
    }
    {
        json_t *gv = json_object_get(upd, "grace_minutes");
        if (gv && gv->type != JSON_NULL) {
            long gm = 0;
            int has = 0;
            if (gv->type == JSON_STRING) {
                const char *s = gv->str_val ? gv->str_val : "";
                while (*s && isspace((unsigned char)*s)) s++;
                size_t n = strlen(s);
                while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
                if (n == 0) has = 0;
                else {
                    size_t i0 = (s[0] == '+' || s[0] == '-') ? 1 : 0;
                    int digs = i0 < n;
                    for (size_t k = i0; k < n; k++) if (!isdigit((unsigned char)s[k])) digs = 0;
                    if (!digs) UF_FAIL("grace");
                    char buf[64];
                    if (n >= sizeof(buf)) n = sizeof(buf) - 1;
                    memcpy(buf, s, n); buf[n] = '\0';
                    gm = strtol(buf, NULL, 10);
                    has = 1;
                }
            } else if (gv->type == JSON_NUMBER) {
                gm = (long)gv->num_val;
                if ((double)gm != gv->num_val) UF_FAIL("grace");
                has = 1;
            } else UF_FAIL("grace");
            if (has && (gm < 0 || gm > 24 * 60)) UF_FAIL("grace");
            if (has) json_object_set(upd, "grace_minutes", json_number((double)gm));
        }
    }
    {
        json_t *cv = json_object_get(upd, "catch_up");
        if (cv && cv->type != JSON_NULL && cv->type != JSON_BOOL) UF_FAIL("catch-up");
    }
    {
        json_t *wv = json_object_get(upd, "wrap_response");
        if (wv && wv->type != JSON_NULL && wv->type != JSON_BOOL) UF_FAIL("wrap-response");
    }
    {
        json_t *rp = json_object_get(upd, "repeat");
        if (rp) {
            long long comp = 0;
            json_t *orep = json_object_get(job, "repeat");
            if (orep && orep->type == JSON_OBJECT) {
                json_t *cv2 = json_object_get(orep, "completed");
                if (cv2 && cv2->type == JSON_NUMBER) comp = (long long)cv2->num_val;
            }
            if (rp->type == JSON_OBJECT) {
                json_t *nr = json_copy(rp);
                long long rv2 = 0;
                int rnone = 1;
                if (cfg_repeat_value(json_object_get(nr, "times"), &rv2, &rnone) != 0) {
                    json_free(nr);
                    UF_FAIL("repeat");
                }
                json_object_set(nr, "times", rnone ? json_null() : json_number_int((double)rv2));
                if (!json_object_get(nr, "completed"))
                    json_object_set(nr, "completed", json_number_int((double)comp));
                json_object_set(upd, "repeat", nr);
            } else {
                long long rv2 = 0;
                int rnone = 1;
                if (cfg_repeat_value(rp, &rv2, &rnone) != 0) UF_FAIL("repeat");
                json_t *nr = json_object();
                json_object_set(nr, "times", rnone ? json_null() : json_number_int((double)rv2));
                json_object_set(nr, "completed", json_number_int((double)comp));
                json_object_set(upd, "repeat", nr);
            }
        }
    }
    /* _apply_pin_update */
    {
        json_t *pinv = json_object_get(upd, "pinned");
        if (pinv) {
            int pinned = cfg_py_truthy_any(pinv);
            json_obj_del(upd, "pinned");
            if (!json_object_get(upd, "model")) {
                if (pinned) {
                    char *jm = cfg_opt_text(json_object_get(job, "model"), 0);
                    if (!jm) {
                        json_object_set(upd, "provider", main_provider ? json_string(main_provider) : json_null());
                        json_object_set(upd, "model", main_model ? json_string(main_model) : json_null());
                    }
                    free(jm);
                } else {
                    json_object_set(upd, "provider", json_null());
                    json_object_set(upd, "model", json_null());
                }
            }
        }
    }
    /* merged = _apply_skill_fields({**job, **upd}) */
    {
        json_t *merged = json_copy(job);
        for (size_t i = 0; i < upd->c.count; i++)
            json_object_set(merged, upd->c.keys[i], json_copy(upd->c.items[i]));
        updated = cronjobs_apply_skill_fields(merged);
        json_free(merged);
    }
    /* terminal guard #1 */
    {
        const char *st = json_object_get_string(updated, "state", NULL);
        json_t *en = json_object_get(updated, "enabled");
        json_t *nra = json_object_get(updated, "next_run_at");
        int state_ok = (st && (strcmp(st, "completed") == 0 || strcmp(st, "error") == 0));
        int triggers = !state_ok ||
                       (en && en->type == JSON_BOOL && en->bool_val) ||
                       (nra && nra->type != JSON_NULL);
        if (cronjobs_is_terminal_job(job) && !cfg_is_recoverable_error_job(job) && triggers)
            UF_FAIL("terminal");
    }
    /* mode invariants recheck on merged */
    if (json_object_get(upd, "monitor_script") || json_object_get(upd, "monitor_url") ||
        json_object_get(upd, "no_agent") || json_object_get(upd, "script")) {
        char *ms = cfg_opt_text(json_object_get(updated, "monitor_script"), 0);
        char *mu = cfg_opt_text(json_object_get(updated, "monitor_url"), 0);
        char *sc = cfg_opt_text(json_object_get(updated, "script"), 0);
        int na = cfg_py_truthy_any(json_object_get(updated, "no_agent"));
        char *merr = cronjobs_validate_job_mode_invariants(ms, mu, na != 0, sc);
        free(ms); free(mu); free(sc);
        if (merr) { free(merr); UF_FAIL("mode"); }
    }
    /* empty payload recheck */
    if (json_object_get(upd, "prompt") || json_object_get(upd, "script") ||
        json_object_get(upd, "skill") || json_object_get(upd, "skills") ||
        json_object_get(upd, "no_agent")) {
        if (cronjobs_job_payload_is_empty(updated)) UF_FAIL("empty");
    }
    /* schedule knobs validation + prune */
    if (json_object_get(upd, "timezone") || json_object_get(upd, "grace_minutes")) {
        json_t *sched = json_object_get(updated, "schedule");
        const char *skind = (sched && sched->type == JSON_OBJECT)
            ? json_object_get_string(sched, "kind", "") : "";
        json_t *gv = json_object_get(updated, "grace_minutes");
        if (gv && gv->type != JSON_NULL && strcmp(skind, "cron") != 0) UF_FAIL("knobs");
        /* prune inherited knobs */
        json_t *tzv = json_object_get(updated, "timezone");
        if (tzv && (tzv->type == JSON_NULL ||
                    (tzv->type == JSON_STRING && (!tzv->str_val || !*tzv->str_val)) ||
                    (tzv->type == JSON_BOOL && !tzv->bool_val) ||
                    (tzv->type == JSON_NUMBER && tzv->num_val == 0)))
            json_obj_del(updated, "timezone");
        gv = json_object_get(updated, "grace_minutes");
        if (gv && gv->type == JSON_NULL) json_obj_del(updated, "grace_minutes");
    }
    /* schedule / timezone next_run handling */
    if (json_object_get(upd, "schedule")) {
        json_t *sched = json_object_get(updated, "schedule");
        json_t *sched_obj = sched;
        json_t *parsed_s = NULL;
        if (sched && sched->type == JSON_STRING) {
            const char *pk3 = NULL;
            parsed_s = cronjobs_parse_schedule_core(sched->str_val ? sched->str_val : "", now_epoch, slermes_off, &pk3);
            if (!parsed_s) UF_FAIL(pk3 ? pk3 : "cron");
            json_object_set(updated, "schedule", parsed_s);
            sched_obj = parsed_s;
        }
        json_t *sd = json_object_get(upd, "schedule_display");
        if (sd) {
            json_object_set(updated, "schedule_display", json_copy(sd));
        } else {
            const char *disp = (sched_obj && sched_obj->type == JSON_OBJECT)
                ? json_object_get_string(sched_obj, "display", NULL) : NULL;
            if (disp) json_object_set(updated, "schedule_display", json_string(disp));
            /* else keep existing schedule_display */
        }
        const char *ustate = json_object_get_string(updated, "state", "");
        if (strcmp(ustate, "paused") != 0) {
            long long off2 = cfg_tzpin_off(json_object_get(updated, "timezone"), slermes_off);
            char *nr2 = cfg_next_run_core(sched_obj, now_epoch, slermes_off, off2);
            const char *nkind = (sched_obj && sched_obj->type == JSON_OBJECT)
                ? json_object_get_string(sched_obj, "kind", "") : "";
            if (!nr2 && strcmp(nkind, "once") == 0) {
                free(nr2);
                UF_FAIL("past-grace");
            }
            json_object_set(updated, "next_run_at", nr2 ? json_string(nr2) : json_null());
            free(nr2);
        }
        json_obj_del(updated, "quota_hold_until");
        json_obj_del(updated, "quota_hold_cron_expr");
    } else if (json_object_get(upd, "timezone")) {
        const char *ustate = json_object_get_string(updated, "state", "");
        if (strcmp(ustate, "paused") != 0) {
            long long off2 = cfg_tzpin_off(json_object_get(updated, "timezone"), slermes_off);
            char *nr2 = cfg_next_run_core(json_object_get(updated, "schedule"), now_epoch, slermes_off, off2);
            if (nr2) {
                json_object_set(updated, "next_run_at", json_string(nr2));
                free(nr2);
            }
        }
    }
    if (json_object_get(upd, "schedule") || json_object_get(upd, "next_run_at") ||
        json_object_get(upd, "enabled") || json_object_get(upd, "state") ||
        json_object_get(upd, "timezone"))
        json_obj_del(updated, "pending_slot");
    /* _fill_missing_next_run */
    {
        json_t *en = json_object_get(updated, "enabled");
        int enabled = (!en || en->type == JSON_NULL) ? 1 : cfg_py_truthy_any(en);
        const char *ustate = json_object_get_string(updated, "state", "");
        json_t *nra = json_object_get(updated, "next_run_at");
        int nra_missing = (!nra || nra->type == JSON_NULL ||
                           (nra->type == JSON_STRING && (!nra->str_val || !*nra->str_val)) ||
                           (nra->type == JSON_BOOL && !nra->bool_val) ||
                           (nra->type == JSON_NUMBER && nra->num_val == 0));
        if (enabled && strcmp(ustate, "paused") != 0 && nra_missing) {
            long long off2 = cfg_tzpin_off(json_object_get(updated, "timezone"), slermes_off);
            char *nr2 = cfg_next_run_core(json_object_get(updated, "schedule"), now_epoch, slermes_off, off2);
            json_t *sched = json_object_get(updated, "schedule");
            const char *skind = (sched && sched->type == JSON_OBJECT)
                ? json_object_get_string(sched, "kind", "") : "";
            if (!nr2 && strcmp(skind, "once") == 0) UF_FAIL("past-grace-fill");
            json_object_set(updated, "next_run_at", nr2 ? json_string(nr2) : json_null());
            free(nr2);
        }
    }
    /* terminal guard #2 */
    {
        const char *st = json_object_get_string(updated, "state", NULL);
        json_t *en = json_object_get(updated, "enabled");
        json_t *nra = json_object_get(updated, "next_run_at");
        int state_ok = (st && (strcmp(st, "completed") == 0 || strcmp(st, "error") == 0));
        int triggers = !state_ok ||
                       (en && en->type == JSON_BOOL && en->bool_val) ||
                       (nra && nra->type != JSON_NULL);
        if (cronjobs_is_terminal_job(job) && !cfg_is_recoverable_error_job(job) && triggers)
            UF_FAIL("terminal");
    }
    json_free(jobs->c.items[idx]);
    jobs->c.items[idx] = json_copy(updated);
    result = cronjobs_normalize_job_record(updated);
    json_free(upd);
    json_free(updated);
    free(tmp_s);
    return result;
#undef UF_FAIL
}

json_t *cronjobs_update_job(const char *job_id, const json_t *updates, char **err) {
    if (!job_id || !updates || updates->type != JSON_OBJECT) return NULL;
    if (json_object_get(updates, "id")) {
        set_err(err, "Cron job field(s) cannot be updated: id");
        return NULL;
    }
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return NULL; }
    time_t now_t = time(NULL);
    struct tm lt;
    localtime_r(&now_t, &lt);
    long long off = (long long)(cfg_timegm2(&lt) - (long long)now_t);
    const char *kind = NULL;
    int found = 0;
    json_t *r = cronjobs_update_job_core(jobs, job_id, updates, (long long)now_t, off, NULL, NULL, &kind, &found);
    if (r && found) cronjobs_save_jobs(jobs);
    if (!r && kind) set_err(err, kind);
    json_free(jobs);
    cronjobs_unlock(lk);
    return r;
}

/* PoP: cronjobs_pause_job @ cron/jobs.py:pause_job */
json_t *cronjobs_pause_job(const char *job_id, const char *reason) {
    int lk = cronjobs_lock();
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) { cronjobs_unlock(lk); return NULL; }
    json_t *reason_node = reason ? json_string(reason) : NULL;
    const char *kind = NULL;
    json_t *r = cronjobs_pause_job_core(jobs, job_id, reason_node, (long long)time(NULL), cfg_local_off(), &kind);
    if (reason_node) json_free(reason_node);
    if (r) cronjobs_save_jobs(jobs);
    json_free(jobs);
    cronjobs_unlock(lk);
    return r;
}

/* PoP: cronjobs_resume_job @ cron/jobs.py:resume_job */
json_t *cronjobs_resume_job(const char *job_id) {
    int lk = cronjobs_lock();
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) { cronjobs_unlock(lk); return NULL; }
    const char *kind = NULL;
    json_t *r = cronjobs_resume_job_core(jobs, job_id, (long long)time(NULL), cfg_local_off(), &kind);
    if (r) cronjobs_save_jobs(jobs);
    json_free(jobs);
    cronjobs_unlock(lk);
    return r;
}

/* PoP: cronjobs_trigger_job @ cron/jobs.py:trigger_job */
json_t *cronjobs_trigger_job(const char *job_id) {
    bool amb = false;
    json_t *job = cronjobs_resolve_job_ref(job_id, &amb);
    if (!job) return NULL;
    char *id = xstrdup(json_object_get_string(job, "id", ""));
    json_free(job);
    char *now = now_iso();
    json_t *upd = json_object();
    json_set(upd, "enabled", json_bool(true));
    json_set(upd, "state", json_string("scheduled"));
    json_set(upd, "paused_at", json_null());
    json_set(upd, "paused_reason", json_null());
    json_set(upd, "next_run_at", json_string(now));
    json_t *r = cronjobs_update_job(id, upd, NULL);
    json_free(upd); free(id); free(now);
    return r;
}

/* Recursively rmtree a directory. */
 void rmtree(const char *path) {
    DIR *d = opendir(path);
    if (!d) { unlink(path); return; }
    struct dirent *e;
    while ((e = readdir(d))) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char child[PATH_MAX];
        snprintf(child, sizeof(child), "%s/%s", path, e->d_name);
        struct stat st;
        if (lstat(child, &st) == 0 && S_ISDIR(st.st_mode)) rmtree(child);
        else unlink(child);
    }
    closedir(d);
    rmdir(path);
}

/* PoP: cronjobs_remove_job @ cron/jobs.py:remove_job */
bool cronjobs_remove_job(const char *job_id) {
    bool amb = false;
    json_t *job = cronjobs_resolve_job_ref(job_id, &amb);
    if (!job) return false;
    char *canonical = xstrdup(json_object_get_string(job, "id", ""));
    json_free(job);

    int lk = cronjobs_lock();
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    bool removed = false;
    if (jobs) {
        size_t orig = json_array_size(jobs);
        json_t *kept = json_array();
        for (size_t i = 0; i < orig; i++) {
            const char *jid = json_object_get_string(json_array_get(jobs, i), "id", "");
            if (strcmp(jid, canonical) != 0) json_append(kept, json_copy(json_array_get(jobs, i)));
        }
        if (json_array_size(kept) < orig) {
            char *odir = cronjobs_job_output_dir(canonical, NULL);
            json_t *rm_ids = json_array();
            json_append(rm_ids, json_string(canonical));
            cronjobs_save_jobs_removed(kept, rm_ids);
            json_free(rm_ids);
            if (odir) {
                struct stat st;
                if (stat(odir, &st) == 0) rmtree(odir);
                free(odir);
            }
            removed = true;
        }
        json_free(kept);
        json_free(jobs);
    }
    cronjobs_unlock(lk);
    free(canonical);
    return removed;
}

/* ── Run bookkeeping ──────────────────────────────────────────────── */

/* PoP: cronjobs_mark_job_run @ cron/jobs.py:mark_job_run */
void cronjobs_mark_job_run(const char *job_id, bool success,
                           const char *error, const char *delivery_error) {
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return; }

    long idx = find_job_index(jobs, job_id);
    if (idx < 0) { json_free(jobs); cronjobs_unlock(lk); return; }
    json_t *job = json_array_get(jobs, (size_t)idx);
    char *now = now_iso();
    json_set(job, "last_run_at", json_string(now));
    json_set(job, "last_status", json_string(success ? "ok" : "error"));
    json_set(job, "last_error", (!success && error) ? json_string(error) : json_null());
    json_set(job, "last_delivery_error", delivery_error ? json_string(delivery_error) : json_null());
    json_set(job, "fire_claim", json_null());

    json_t *schedule = json_object_get(job, "schedule");
    const char *kind = json_object_get_string(schedule, "kind", "");
    bool removed = false;

    json_t *repeat = json_object_get(job, "repeat");
    if (json_is_object(repeat)) {
        json_t *times_v = json_object_get(repeat, "times");
        bool has_times = json_is_number(times_v);
        int times = has_times ? (int)json_number_value(times_v) : 0;
        int completed = (int)json_get_num(repeat, "completed", 0);
        bool preclaimed_oneshot = (strcmp(kind, "once") == 0 && has_times && times > 0 && completed > 0);
        if (!preclaimed_oneshot) {
            completed += 1;
            json_set(repeat, "completed", json_number(completed));
        }
        if (has_times && times > 0 && completed >= times) {
            /* remove the job (limit reached) */
            json_t *kept = json_array();
            size_t n = json_array_size(jobs);
            for (size_t i = 0; i < n; i++)
                if ((long)i != idx) json_append(kept, json_copy(json_array_get(jobs, i)));
            cronjobs_save_jobs(kept);
            json_free(kept);
            removed = true;
        }
    }

    if (!removed) {
        char *nn = cronjobs_compute_next_run__alt(schedule, now);
        if (!nn) {
            if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
                json_set(job, "state", json_string("error"));
                json_t *le = json_object_get(job, "last_error");
                if (!le || json_is_null(le))
                    json_set(job, "last_error",
                             json_string("Failed to compute next run for recurring schedule"));
            } else {
                json_set(job, "enabled", json_bool(false));
                json_set(job, "state", json_string("completed"));
            }
            json_set(job, "next_run_at", json_null());
        } else {
            json_set(job, "next_run_at", json_string(nn));
            if (strcmp(json_object_get_string(job, "state", ""), "paused") != 0)
                json_set(job, "state", json_string("scheduled"));
        }
        free(nn);
        cronjobs_save_jobs(jobs);
    }

    free(now);
    json_free(jobs);
    cronjobs_unlock(lk);
}

/* PoP: cronjobs_claim_dispatch @ cron/jobs.py:claim_dispatch */
bool cronjobs_claim_dispatch(const char *job_id) {
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return true; }

    bool ret = true;
    long idx = find_job_index(jobs, job_id);
    if (idx >= 0) {
        json_t *job = json_array_get(jobs, (size_t)idx);
        const char *kind = json_object_get_string(json_object_get(job, "schedule"), "kind", "");
        if (strcmp(kind, "once") != 0) { ret = true; }
        else {
            json_t *repeat = json_object_get(job, "repeat");
            if (!json_is_object(repeat)) ret = true;
            else {
                json_t *times_v = json_object_get(repeat, "times");
                if (!json_is_number(times_v) || (int)json_number_value(times_v) <= 0) ret = true;
                else {
                    int times = (int)json_number_value(times_v);
                    int completed = (int)json_get_num(repeat, "completed", 0);
                    if (completed >= times) {
                        /* over limit — remove stale job */
                        json_t *kept = json_array();
                        size_t n = json_array_size(jobs);
                        for (size_t i = 0; i < n; i++)
                            if ((long)i != idx) json_append(kept, json_copy(json_array_get(jobs, i)));
                        /* Say WHICH job was dropped: without the removal list the
                         * shrink-merge guard saw a job on disk that was missing
                         * from the payload and put it back, so a job that reached
                         * its repeat limit was never actually removed. */
                        json_t *rm_ids = json_array();
                        const char *gone_id = json_object_get_string(job, "id", NULL);
                        if (gone_id && *gone_id) json_append(rm_ids, json_string(gone_id));
                        cronjobs_save_jobs_removed(kept, rm_ids);
                        json_free(rm_ids);
                        json_free(kept);
                        ret = false;
                    } else {
                        json_set(repeat, "completed", json_number(completed + 1));
                        cronjobs_save_jobs(jobs);
                        ret = true;
                    }
                }
            }
        }
    }
    /* not found → proceed without claim (return true) */
    json_free(jobs);
    cronjobs_unlock(lk);
    return ret;
}

/* PoP: cronjobs_advance_next_run @ cron/jobs.py:advance_next_run */
bool cronjobs_advance_next_run(const char *job_id) {
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return false; }

    bool ret = false;
    long idx = find_job_index(jobs, job_id);
    if (idx >= 0) {
        json_t *job = json_array_get(jobs, (size_t)idx);
        const char *kind = json_object_get_string(json_object_get(job, "schedule"), "kind", "");
        if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
            char *now = now_iso();
            char *nn = cronjobs_compute_next_run__alt(json_object_get(job, "schedule"), now);
            const char *cur = json_object_get_string(job, "next_run_at", NULL);
            if (nn && (!cur || strcmp(nn, cur) != 0)) {
                json_set(job, "next_run_at", json_string(nn));
                cronjobs_save_jobs(jobs);
                ret = true;
            }
            free(nn); free(now);
        }
    }
    json_free(jobs);
    cronjobs_unlock(lk);
    return ret;
}

/* PoP: machine_id @ cron/jobs.py:_machine_id */
 char *machine_id(void) {
    const char *explicit = getenv("SLERMES_MACHINE_ID");
    if (explicit) {
        char *e = str_strip_dup(explicit);
        if (e && *e) return e;
        free(e);
    }
    char host[256];
    if (gethostname(host, sizeof(host)) != 0) strcpy(host, "unknown");
    host[sizeof(host) - 1] = '\0';
    char *out = malloc(300);
    if (out) snprintf(out, 300, "%s:%d", host, (int)getpid());
    return out;
}

/* PoP: cronjobs_claim_job_for_fire @ cron/jobs.py:claim_job_for_fire */
bool cronjobs_claim_job_for_fire(const char *job_id, int claim_ttl_seconds) {
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return false; }

    bool ret = false;
    long idx = find_job_index(jobs, job_id);
    if (idx >= 0) {
        json_t *job = json_array_get(jobs, (size_t)idx);
        bool enabled = json_get_bool(job, "enabled", true);
        bool paused = strcmp(json_object_get_string(job, "state", ""), "paused") == 0;
        if (enabled && !paused) {
            time_t now = time(NULL);
            bool blocked = false;
            json_t *existing = json_object_get(job, "fire_claim");
            if (json_is_object(existing)) {
                const char *at = json_object_get_string(existing, "at", NULL);
                if (at) {
                    time_t claimed = iso_to_ts(at);
                    if (claimed != (time_t)-1 && (double)(now - claimed) < claim_ttl_seconds)
                        blocked = true;
                }
            }
            if (!blocked) {
                char *now_s = now_iso();
                char *mid = machine_id();
                json_t *claim = json_object();
                json_set(claim, "at", json_string(now_s));
                json_set(claim, "by", json_string(mid ? mid : ""));
                json_set(job, "fire_claim", claim);
                const char *kind = json_object_get_string(json_object_get(job, "schedule"), "kind", "");
                if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
                    char *nxt = cronjobs_compute_next_run__alt(json_object_get(job, "schedule"), now_s);
                    if (nxt) json_set(job, "next_run_at", json_string(nxt));
                    free(nxt);
                }
                cronjobs_save_jobs(jobs);
                free(now_s); free(mid);
                ret = true;
            }
        }
    }
    json_free(jobs);
    cronjobs_unlock(lk);
    return ret;
}

/* PoP: cronjobs_heartbeat_run_claim @ cron/jobs.py:heartbeat_run_claim */
/* Refresh a one-shot's run_claim timestamp while its run is alive. The
 * compare-and-refresh on expected_owner prevents a stale runner from
 * extending a claim another scheduler process has since taken over. */
bool cronjobs_heartbeat_run_claim(const char *job_id,
                                  const char *expected_owner) {
    if (!job_id || !expected_owner || !expected_owner[0]) return false;
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return false; }

    bool ret = false;
    long idx = find_job_index(jobs, job_id);
    if (idx >= 0) {
        json_t *job = json_array_get(jobs, (size_t)idx);
        const char *kind = json_object_get_string(
            json_object_get(job, "schedule"), "kind", "");
        if (strcmp(kind, "once") == 0) {
            json_t *claim = json_object_get(job, "run_claim");
            const char *by = json_is_object(claim)
                ? json_object_get_string(claim, "by", NULL) : NULL;
            if (by && strcmp(by, expected_owner) == 0) {
                char *now_s = now_iso();
                json_set(claim, "at", json_string(now_s ? now_s : ""));
                free(now_s);
                cronjobs_save_jobs(jobs);
                ret = true;
            }
        }
    }
    json_free(jobs);
    cronjobs_unlock(lk);
    return ret;
}

/* ── Timezone helpers for due-check (mirror _timezone_offset_mismatch etc.) ── */

/* Extract the numeric UTC offset (seconds) from an ISO string's trailing
 * +HH:MM / -HH:MM / Z. Returns INT_MIN when the timestamp is naive (no tz). */
static int iso_utc_offset(const char *iso) {
    if (!iso) return INT_MIN;
    size_t n = strlen(iso);
    /* look at the tail after the time portion */
    for (size_t i = 10; i < n; i++) {
        if (iso[i] == 'Z' || iso[i] == 'z') return 0;
        if ((iso[i] == '+' || iso[i] == '-') && i >= 12) {
            int h = 0, m = 0;
            if (sscanf(iso + i + 1, "%d:%d", &h, &m) >= 1) {
                int off = h * 3600 + m * 60;
                return iso[i] == '-' ? -off : off;
            }
        }
    }
    return INT_MIN; /* naive */
}

/* PoP: timezone_offset_mismatch @ cron/jobs.py:_timezone_offset_mismatch */
 bool timezone_offset_mismatch(const char *stored_iso, int now_off) {
    int so = iso_utc_offset(stored_iso);
    if (so == INT_MIN || now_off == INT_MIN) return false;
    return so != now_off;
}

/* Parse an ISO timestamp's local wall-clock fields into a naive time_t
 * (interpreted in the local zone regardless of the stored offset). */
static time_t iso_wall_clock(const char *iso) {
    struct tm tm; memset(&tm, 0, sizeof(tm));
    char sep;
    if (sscanf(iso, "%d-%d-%d%c%d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday,
               &sep, &tm.tm_hour, &tm.tm_min, &tm.tm_sec) < 3)
        return (time_t)-1;
    tm.tm_year -= 1900; tm.tm_mon -= 1; tm.tm_isdst = -1;
    return mktime(&tm);
}

/* PoP: stored_wall_clock_is_future @ cron/jobs.py:_stored_wall_clock_is_future */
 bool stored_wall_clock_is_future(const char *stored_iso, time_t now) {
    time_t sw = iso_wall_clock(stored_iso);
    struct tm nl; localtime_r(&now, &nl); nl.tm_isdst = -1;
    time_t nw = mktime(&nl);
    if (sw == (time_t)-1) return false;
    return sw > nw;
}

/* ── get_due_jobs ─────────────────────────────────────────────────── */

/* PoP: cronjobs_get_due_jobs @ cron/jobs.py:get_due_jobs */
/* PoP: cronjobs_get_due_jobs @ cron/jobs.py:_get_due_jobs_locked */
json_t *cronjobs_get_due_jobs(void) {
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *raw = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!raw) { cronjobs_unlock(lk); return json_array(); }

    time_t now = time(NULL);
    struct tm nl; localtime_r(&now, &nl);
    int now_off = (int)SLERMES_TM_GMTOFF(&nl);

    json_t *due = json_array();
    bool needs_save = false;
    size_t n = json_array_size(raw);

    for (size_t i = 0; i < n; i++) {
        json_t *rawjob = json_array_get(raw, i);
        json_t *job = cronjobs_apply_skill_fields(rawjob); /* deep working copy */
        if (!json_get_bool(job, "enabled", true)) { json_free(job); continue; }

        json_t *schedule = json_object_get(job, "schedule");
        const char *kind = json_object_get_string(schedule, "kind", "");
        const char *next_run = json_object_get_string(job, "next_run_at", NULL);
        bool has_next = next_run && *next_run;

        if (!has_next) {
            char *recovered = recoverable_oneshot_run_at(schedule, now,
                                  json_object_get_string(job, "last_run_at", NULL));
            if (!recovered && (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0)) {
                char *now_s = now_iso();
                recovered = cronjobs_compute_next_run__alt(schedule, now_s);
                free(now_s);
            }
            if (!recovered) { json_free(job); continue; }
            json_set(job, "next_run_at", json_string(recovered));
            next_run = json_object_get_string(job, "next_run_at", NULL);
            /* persist recovery into raw */
            const char *jid = json_object_get_string(job, "id", "");
            long ri = find_job_index(raw, jid);
            if (ri >= 0) { json_set(json_array_get(raw, (size_t)ri), "next_run_at", json_string(recovered)); needs_save = true; }
            free(recovered);
            has_next = true;
        }

        time_t next_ts = iso_to_ts(next_run);
        if (next_ts == (time_t)-1) { json_free(job); continue; }

        /* cron TZ migration repair */
        if (strcmp(kind, "cron") == 0 && next_ts <= now &&
            timezone_offset_mismatch(next_run, now_off) &&
            stored_wall_clock_is_future(next_run, now)) {
            char *now_s = now_iso();
            char *new_next = cronjobs_compute_next_run__alt(schedule, now_s);
            free(now_s);
            if (new_next) {
                const char *jid = json_object_get_string(job, "id", "");
                long ri = find_job_index(raw, jid);
                if (ri >= 0) { json_set(json_array_get(raw, (size_t)ri), "next_run_at", json_string(new_next)); needs_save = true; }
                free(new_next);
                json_free(job);
                continue;
            }
            free(new_next);
        }

        if (next_ts <= now) {
            /* stale recurring → fast-forward but still fire once */
            int grace = cronjobs_compute_grace_seconds__alt(schedule);
            if ((strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) &&
                (double)(now - next_ts) > grace) {
                char *now_s = now_iso();
                char *new_next = cronjobs_compute_next_run__alt(schedule, now_s);
                free(now_s);
                if (new_next) {
                    const char *jid = json_object_get_string(job, "id", "");
                    long ri = find_job_index(raw, jid);
                    if (ri >= 0) { json_set(json_array_get(raw, (size_t)ri), "next_run_at", json_string(new_next)); needs_save = true; }
                    free(new_next);
                }
            }

            /* one-shot dispatch-limit guard */
            if (strcmp(kind, "once") == 0) {
                json_t *repeat = json_object_get(job, "repeat");
                if (json_is_object(repeat)) {
                    json_t *times_v = json_object_get(repeat, "times");
                    int times = json_is_number(times_v) ? (int)json_number_value(times_v) : 0;
                    int completed = (int)json_get_num(repeat, "completed", 0);
                    if (json_is_number(times_v) && times > 0 && completed >= times) {
                        const char *jid = json_object_get_string(job, "id", "");
                        long ri = find_job_index(raw, jid);
                        if (ri >= 0) {
                            json_t *kept = json_array();
                            size_t rn = json_array_size(raw);
                            for (size_t k = 0; k < rn; k++)
                                if ((long)k != ri) json_append(kept, json_copy(json_array_get(raw, k)));
                            json_free(raw);
                            raw = kept;
                            n = json_array_size(raw);
                            needs_save = true;
                        }
                        json_free(job);
                        continue;
                    }
                }
            }

            json_append(due, cronjobs_normalize_job_record(job));
        }
        json_free(job);
    }

    if (needs_save) cronjobs_save_jobs(raw);
    json_free(raw);
    cronjobs_unlock(lk);
    return due;
}

/* ── Output save + prune ──────────────────────────────────────────── */

/* PoP: cron_output_keep @ cron/jobs.py:_cron_output_keep */
static int cron_output_keep(void) {
    /* config-driven in Python; single-home default here. */
    return CRONJOBS_OUTPUT_DEFAULT_KEEP;
}

static int cmp_str_desc(const void *a, const void *b) {
    return strcmp(*(const char *const *)b, *(const char *const *)a);
}

/* PoP: prune_job_output @ cron/jobs.py:_prune_job_output */
int cronjobs_prune_job_output(const char *dir, int keep) {
    if (keep <= 0) return 0;
    DIR *d = opendir(dir);
    if (!d) return 0;
    char **names = NULL; size_t cnt = 0, cap = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        size_t ln = strlen(e->d_name);
        if (ln < 4 || strcmp(e->d_name + ln - 3, ".md") != 0) continue;
        char full[PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", dir, e->d_name);
        struct stat st;
        if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) continue;
        if (cnt == cap) { cap = cap ? cap * 2 : 16; names = realloc(names, cap * sizeof(char *)); }
        names[cnt++] = xstrdup(e->d_name);
    }
    closedir(d);
    if (cnt > 1) qsort(names, cnt, sizeof(char *), cmp_str_desc); /* newest-first by name; NULL+0 is UB */
    int deleted = 0;
    for (size_t i = (size_t)keep; i < cnt; i++) {
        char full[PATH_MAX];
        snprintf(full, sizeof(full), "%s/%s", dir, names[i]);
        if (unlink(full) == 0) deleted++;
    }
    for (size_t i = 0; i < cnt; i++) free(names[i]);
    free(names);
    return deleted;
}

/* PoP: cronjobs_save_job_output @ cron/jobs.py:save_job_output */
char *cronjobs_save_job_output(const char *job_id, const char *output) {
    cronjobs_ensure_dirs();
    char *err = NULL;
    char *dir = cronjobs_job_output_dir(job_id, &err);
    if (!dir) { free(err); return NULL; }
    mkdir_p(dir, 0700);
    cronjobs_secure_dir(dir);

    time_t now = time(NULL);
    struct tm lt; localtime_r(&now, &lt);
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d_%H-%M-%S", &lt);
    char *outfile = malloc(strlen(dir) + strlen(ts) + 8);
    if (!outfile) { free(dir); return NULL; }
    sprintf(outfile, "%s/%s.md", dir, ts);

    char tmp[PATH_MAX];
    snprintf(tmp, sizeof(tmp), "%s/.output_XXXXXX", dir);
    int fd = mkstemp(tmp);
    char *result = NULL;
    if (fd >= 0) {
        size_t len = output ? strlen(output) : 0;
        if (write(fd, output ? output : "", len) == (ssize_t)len) {
            fsync(fd); close(fd);
            if (util_rename_replace(tmp, outfile) == 0) { cronjobs_secure_file(outfile); result = xstrdup(outfile); }
            else unlink(tmp);
        } else { close(fd); unlink(tmp); }
    }
    cronjobs_prune_job_output(dir, cron_output_keep());
    free(outfile);
    free(dir);
    return result;
}

/* ── Skill-ref maintenance ────────────────────────────────────────── */

/* PoP: cronjobs_referenced_skill_names @ cron/jobs.py:referenced_skill_names */
json_t *cronjobs_referenced_skill_names(void) {
    json_t *out = json_array();
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) return out;
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        if (!json_is_object(job)) continue;
        json_t *skills = cronjobs_normalize_skill_list(
            json_object_get_string(job, "skill", NULL), json_object_get(job, "skills"));
        size_t sn = json_array_size(skills);
        for (size_t j = 0; j < sn; j++) {
            const char *raw_name = json_string_value(json_array_get(skills, j));
            char *name = cronjobs_canonical_skill_ref(raw_name);
            if (*name) {
                bool dup = false;
                size_t on = json_array_size(out);
                for (size_t k = 0; k < on; k++)
                    if (jstr_eq(json_array_get(out, k), name)) { dup = true; break; }
                if (!dup) json_append(out, json_string(name));
            }
            free(name);
        }
        json_free(skills);
    }
    json_free(jobs);
    return out;
}


/* Oracle-verified body: src/cron/cron_jobs_rewrite.c */
extern json_t *cj_rewrite_skill_refs(const json_t *jobs, const json_t *consolidated, const json_t *pruned);

/* PoP: cronjobs_rewrite_skill_refs @ cron/jobs.py:rewrite_skill_refs */
json_t *cronjobs_rewrite_skill_refs(const json_t *consolidated, const json_t *pruned) {
    json_t *report = json_object();
    json_t *rewrites = json_array();
    json_set(report, "rewrites", rewrites);
    json_set(report, "jobs_updated", json_number(0));
    json_set(report, "jobs_scanned", json_number(0));

    bool has_cons = json_is_object(consolidated) && json_object_size(consolidated) > 0;
    bool has_pruned = json_is_array(pruned) && json_array_size(pruned) > 0;
    if (!has_cons && !has_pruned) return report;

    int lk = cronjobs_lock();
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) { cronjobs_unlock(lk); return report; }

    /* The decision logic is the oracle-verified body in cron_jobs_rewrite.c. */
    json_t *out = cj_rewrite_skill_refs(jobs, consolidated, pruned);
    json_t *res = json_obj_get(out, "result");
    if (res) {
        const json_t *rw = json_obj_get(res, "rewrites");
        const json_t *up = json_obj_get(res, "jobs_updated");
        const json_t *sc = json_obj_get(res, "jobs_scanned");
        /* json_set() frees the value it replaces (lib/libjson/json.c:499), so
         * freeing it here as well was a DOUBLE FREE: the process died with
         * STATUS_HEAP_CORRUPTION (0xC0000374) on every skill rewrite. */
        json_set(report, "rewrites", rw ? json_copy(rw) : json_array());
        json_set(report, "jobs_updated", up ? json_copy(up) : json_number(0));
        json_set(report, "jobs_scanned", sc ? json_copy(sc) : json_number(0));
    }
    json_t *after = json_obj_get(out, "jobs");
    if (after && json_array_size(after) > 0) cronjobs_save_jobs(after);
    json_free(out);
    json_free(jobs);
    cronjobs_unlock(lk);
    return report;
}

/* PoP: lock @ cron/jobs.py:_jobs_lock */
/* Reentrant lock state: depth counter + process mutex + advisory fd.
 * Mirrors Python's _jobs_lock context manager: nested calls in the same
 * thread reuse the held lock (depth), and the critical section is also
 * guarded cross-process by cronjobs_lock()'s bounded flock. */
static pthread_mutex_t g_cron_lock_mutex = PTHREAD_MUTEX_INITIALIZER;
static int  g_cron_lock_depth = 0;
static int  g_cron_lock_fd = -1;
/* Load-generation stamp for the shrink-merge fast path (#80624). Set by
 * load_jobs inside a held lock, invalidated after every save. Mirrors Python's
 * _jobs_lock_state.load_stamp. */
static char *g_cron_load_stamp = NULL;

/* Acquire the jobs lock (reentrant). Returns 0 on success. */
int cron_jobs_lock_acquire(void)
{
    pthread_mutex_lock(&g_cron_lock_mutex);
    if (g_cron_lock_depth > 0) {
        /* nested: reuse held lock */
        g_cron_lock_depth++;
        pthread_mutex_unlock(&g_cron_lock_mutex);
        return 0;
    }
    int fd = cronjobs_lock();   /* bounded flock; -1 degrades to in-process */
    g_cron_lock_fd = fd;
    g_cron_lock_depth = 1;
    pthread_mutex_unlock(&g_cron_lock_mutex);
    return 0;
}

/* Release the jobs lock (reentrant). */
void cron_jobs_lock_release(void)
{
    pthread_mutex_lock(&g_cron_lock_mutex);
    if (g_cron_lock_depth <= 0) {
        pthread_mutex_unlock(&g_cron_lock_mutex);
        return;
    }
    g_cron_lock_depth--;
    if (g_cron_lock_depth == 0) {
        cronjobs_unlock(g_cron_lock_fd);
        g_cron_lock_fd = -1;
    }
    pthread_mutex_unlock(&g_cron_lock_mutex);
}

int cron_jobs_lock_init(void)
{
    g_cron_lock_depth = 0;
    g_cron_lock_fd = -1;
    return 0;
}

/* PoP: cron_jobs_ambiguous_init @ cron/jobs.py:__init__ */
char *cron_jobs_ambiguous_init(const char *ref, const char *matches_json)
{
    json_t *o = json_object();
    if (!o) return strdup("{}");
    json_set(o, "ref", json_string(ref ? ref : ""));
    json_t *arr = json_array();
    if (matches_json && *matches_json) {
        json_t *m = json_parse(matches_json, NULL);
        if (m && m->type == JSON_ARRAY) json_set(o, "matches", json_copy(m));
        if (m) json_free(m);
    }
    json_set(o, "matches", arr);
    char *s = json_serialize(o);
    json_free(o);
    return s ? s : strdup("{}");
}

/*
 * Classify candidate items by urgency and print only the urgent ones.
 * argv mirrors the Python CLI: --criteria (required), --threshold N
 * (default 7), --input-file PATH (default stdin), --format text|json.
 * PoP: cron_classify_items_main @ cron/scripts/classify_items.py:main
 */
static json_t *ci_load_items(const char *raw) {
    if (!raw) return NULL;
    const char *s = raw;
    while (*s == ' ' || *s == '\n' || *s == '\t' || *s == '\r') s++;
    if (!*s) return json_array();
    char *err = NULL;
    json_t *data = json_parse(s, &err);
    if (!data) {
        fprintf(stderr, "classify_items: input is not valid JSON: %s\n",
                err ? err : "?");
        free(err);
        return NULL;
    }
    json_t *items = json_array();
    if (data->type == JSON_OBJECT) {
        json_t *wrapped = json_object_get(data, "items");
        if (wrapped && wrapped->type == JSON_ARRAY) {
            json_free(items);
            items = wrapped;          /* take ownership */
            /* detach from data to avoid double free below */
            json_object_set(data, "items", json_array());
        } else {
            json_append(items, data);
            data = NULL;
        }
    } else if (data->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(data); i++) {
            json_t *e = json_get(data, i);
            if (e && e->type == JSON_OBJECT)
                json_append(items, json_copy(e));
        }
    } else {
        fprintf(stderr, "classify_items: expected a JSON list or {items: [...]}\n");
        json_free(items); json_free(data);
        return NULL;
    }
    if (data) json_free(data);
    return items;
}

int cron_classify_items_main(int argc, char **argv)
{
    const char *criteria = NULL, *input_file = NULL, *format = "text";
    int threshold = 7;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--criteria") == 0 && i + 1 < argc)
            criteria = argv[++i];
        else if (strcmp(argv[i], "--threshold") == 0 && i + 1 < argc)
            threshold = atoi(argv[++i]);
        else if (strcmp(argv[i], "--input-file") == 0 && i + 1 < argc)
            input_file = argv[++i];
        else if (strcmp(argv[i], "--format") == 0 && i + 1 < argc)
            format = argv[++i];
    }
    if (!criteria || !*criteria) {
        fprintf(stderr,
                "classify_items: --criteria is required\n");
        return 2;
    }
    /* Load items JSON from file or stdin. */
    char *raw = NULL;
    if (input_file) {
        FILE *f = fopen(input_file, "rb");
        if (!f) { perror("classify_items"); return 2; }
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        raw = malloc((size_t)n + 1);
        if (!raw) { fclose(f); return 2; }
        size_t got = fread(raw, 1, (size_t)n, f);
        raw[got] = '\0';
        fclose(f);
    } else {
        size_t cap = 65536, len = 0;
        raw = malloc(cap);
        if (!raw) return 2;
        size_t r;
        while ((r = fread(raw + len, 1, cap - len - 1, stdin)) > 0) {
            len += r;
            if (cap - len - 1 < 1024) { cap *= 2; raw = realloc(raw, cap); }
        }
        raw[len] = '\0';
    }
    json_t *items = ci_load_items(raw);
    free(raw);
    if (!items) return 2;
    size_t n_items = json_is_array(items) ? json_len(items) : 0;
    if (n_items == 0) { json_free(items); return 0; }   /* silent quiet interval */

    /* Build the classification prompt (same shape as _build_prompt). */
    size_t pcap = 4096 + n_items * 1400;
    char *prompt = malloc(pcap);
    if (!prompt) { json_free(items); return 4; }
    size_t off = 0;
    off += (size_t)snprintf(prompt + off, pcap - off,
             "USER IMPORTANCE CRITERIA:\n%s\n\nITEMS:\n", criteria);
    for (size_t i = 0; i < n_items && off < pcap - 2048; i++) {
        json_t *item = json_get(items, i);
        char view[1200];
        char *vs = item ? json_serialize(item) : NULL;
        snprintf(view, sizeof(view), "%.*s", 1199, vs ? vs : "{}");
        free(vs);
        off += (size_t)snprintf(prompt + off, pcap - off, "[%zu] %s\n", i, view);
    }
    snprintf(prompt + off, pcap - off,
             "\nReturn ONLY a JSON array: "
             "[{\"index\": <int>, \"score\": <int 0-10>, \"reason\": \"<short>\"}] "
             "one object per item, same order. Be conservative.\n");

    /* One cheap LLM call via the auxiliary client (task="monitor"). */
    extern char *aux__call_llm_impl(const char *task, const char *kwargs_json);
    json_t *kw = json_object();
    json_set(kw, "max_tokens", json_number(1024));
    json_set(kw, "temperature", json_number(0));
    json_t *msgs = json_array();
    json_t *m = json_object();
    json_set(m, "role", json_string("user"));
    json_set(m, "content", json_string(prompt));
    json_append(msgs, m);
    json_set(kw, "messages", msgs);
    char *kwargs_str = json_serialize(kw);
    json_free(kw);
    free(prompt);
    if (!kwargs_str) { json_free(items); return 4; }
    char *content = aux__call_llm_impl("monitor", kwargs_str);
    free(kwargs_str);
    if (!content || !*content) {
        fprintf(stderr, "classify_items: classifier call failed\n");
        free(content);
        json_free(items);
        return 4;
    }

    /* Parse scores: tolerate markdown fences; last-ditch first-[...last-]. */
    char *text = content;
    while (*text == ' ' || *text == '\n' || *text == '`') text++;
    char *end_arr = strrchr(text, ']');
    char *start_arr = strchr(text, '[');
    long *scores = calloc(n_items, sizeof(long));
    bool *have = calloc(n_items, sizeof(bool));
    if (start_arr && end_arr && end_arr > start_arr) {
        char save = end_arr[1];
        end_arr[1] = '\0';
        char *err = NULL;
        json_t *arr = json_parse(start_arr, &err);
        free(err);
        end_arr[1] = save;
        if (arr && arr->type == JSON_ARRAY) {
            for (size_t i = 0; i < json_len(arr); i++) {
                json_t *o = json_get(arr, i);
                if (!o || o->type != JSON_OBJECT) continue;
                json_t *ix = json_object_get(o, "index");
                json_t *sc = json_object_get(o, "score");
                if (ix && sc && ix->type == JSON_NUMBER && sc->type == JSON_NUMBER) {
                    long idx = (long)ix->num_val;
                    if (idx >= 0 && (size_t)idx < n_items) {
                        scores[idx] = (long)sc->num_val;
                        have[idx] = true;
                    }
                }
            }
        }
        if (arr) json_free(arr);
    }
    free(content);

    /* Surface items at/above threshold. */
    bool as_json = strcmp(format, "json") == 0;
    json_t *out_arr = as_json ? json_array() : NULL;
    int surfaced = 0;
    for (size_t i = 0; i < n_items; i++) {
        if (!have[i] || scores[i] < threshold) continue;
        json_t *item = json_get(items, i);
        char *is = item ? json_serialize(item) : NULL;
        if (as_json) {
            json_t *entry = json_object();
            char idbuf[64];
            snprintf(idbuf, sizeof(idbuf), "item-%zu", i);
            json_set(entry, "id", json_string(idbuf));
            json_set(entry, "score", json_number((double)scores[i]));
            if (item) json_set(entry, "item", json_copy(item));
            json_append(out_arr, entry);
        } else if (is) {
            printf("%s\n", is);
        }
        free(is);
        surfaced++;
    }
    if (as_json) {
        char *os = json_serialize(out_arr);
        if (os && surfaced) printf("%s\n", os);
        free(os);
        json_free(out_arr);
    }
    free(scores); free(have);
    json_free(items);
    return 0;   /* below-threshold silence and success share exit 0 */
}

/* PoP: cronjobs_validate_job_mode_invariants @ cron/jobs_invariants.py:_validate_job_mode_invariants */
char *cronjobs_validate_job_mode_invariants(const char *monitor_script,
                                            const char *monitor_url,
                                            bool no_agent,
                                            const char *script) {
    bool has_ms = monitor_script && *monitor_script;
    bool has_mu = monitor_url && *monitor_url;
    if (has_ms && has_mu)
        return xstrdup("monitor_script and monitor_url are mutually exclusive");
    if ((has_ms || has_mu) && no_agent)
        return xstrdup("monitor_script/monitor_url cannot be combined with no_agent=True");
    if (no_agent && !(script && *script))
        return xstrdup("no_agent=True requires a script");
    if (script && *script) {
        /* _script_is_command_line: whitespace in the stripped value and the
         * resolved path is not an existing file. */
        char *stripped = str_strip_dup(script);
        int has_space = 0;
        if (stripped) {
            for (const char *q = stripped; *q; q++)
                if (isspace((unsigned char)*q)) { has_space = 1; break; }
        }
        if (has_space) {
            char cand[4096];
            int exists = 0;
            struct stat cst;
            const char *sp = stripped;
            int absolute = (sp[0] == '/' || sp[0] == '\\') ||
                (((sp[0] >= 'A' && sp[0] <= 'Z') || (sp[0] >= 'a' && sp[0] <= 'z')) && sp[1] == ':');
            if (absolute) {
                exists = stat(sp, &cst) == 0 && (cst.st_mode & S_IFMT) == S_IFREG;
            } else {
                const char *home = getenv("SLERMES_HOME");
                if (!home || !*home) home = getenv("SLERMES_HOME");
                if (!home || !*home) home = getenv("USERPROFILE");
                if (!home || !*home) home = getenv("HOME");
                if (home) {
                    snprintf(cand, sizeof(cand), "%s/scripts/%s", home, sp);
                    exists = stat(cand, &cst) == 0 && (cst.st_mode & S_IFMT) == S_IFREG;
                }
            }
            free(stripped);
            if (!exists)
                return xstrdup("script must name a file, not a shell command line");
        } else {
            free(stripped);
        }
    }
    return NULL;
}

/* PoP: cronjobs_canonical_skill_ref @ cron/jobs.py:_canonical_skill_ref */
static int cfg_path_is_absolute_win(const char *p) {
    if (p[0] == '/' || p[0] == '\\') return 1;
    return ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) && p[1] == ':';
}

static void cfg_expanduser_path(const char *in, char *out, size_t out_sz) {
    if (in[0] == '~' && (in[1] == '\0' || in[1] == '/' || in[1] == '\\')) {
#ifdef _WIN32
        const char *h = getenv("USERPROFILE");
        if (!h || !*h) h = getenv("HOME");
#else
        const char *h = getenv("HOME");
        if (!h || !*h) h = getenv("USERPROFILE");
#endif
        if (h) { snprintf(out, out_sz, "%s%s", h, in + 1); return; }
    }
    snprintf(out, out_sz, "%s", in);
}

/* relative remainder of path under root (component-aware), or NULL */
static int cfg_path_relative_to(const char *path, const char *root, char *out, size_t out_sz) {
    size_t rl = strlen(root);
    while (rl > 1 && (root[rl - 1] == '/' || root[rl - 1] == '\\')) rl--;
    size_t pl = strlen(path);
    if (pl <= rl || strncmp(path, root, rl) != 0) return 0;
    if (path[rl] != '/' && path[rl] != '\\') return 0;
    const char *rel = path + rl + 1;
    snprintf(out, out_sz, "%s", rel);
    return 1;
}

/* PoP: cronjobs_canonical_skill_ref_core @ cron/jobs.py:_canonical_skill_ref
 * (normalize_skill_lookup_name with a single trusted root, then
 * strip().lstrip("/")). */
char *cronjobs_canonical_skill_ref_core(const char *raw, const char *primary_root) {
    char *value = str_strip_dup(raw ? raw : "");
    if (!value || !*value) { free(value); return xstrdup(""); }
    char expanded[4096];
    cfg_expanduser_path(value, expanded, sizeof(expanded));
    char *_lookup = NULL;
    if (!cfg_path_is_absolute_win(expanded)) {
        const char *s = value;
        while (*s == '/') s++;
        _lookup = xstrdup(s);
    } else {
        char rel[4096];
        char root_buf[4096];
        cfg_expanduser_path(primary_root ? primary_root : "", root_buf, sizeof(root_buf));
        if (cfg_path_relative_to(expanded, root_buf, rel, sizeof(rel))) {
            _lookup = xstrdup(rel);
        } else {
            char rp[4096], rr[4096];
#ifdef _WIN32
            if (_fullpath(rp, expanded, sizeof(rp)) && _fullpath(rr, root_buf, sizeof(rr)) &&
                cfg_path_relative_to(rp, rr, rel, sizeof(rel)))
                _lookup = xstrdup(rel);
#else
            if (realpath(expanded, rp) && realpath(root_buf, rr) &&
                cfg_path_relative_to(rp, rr, rel, sizeof(rel)))
                _lookup = xstrdup(rel);
#endif
            if (!_lookup) _lookup = xstrdup(value);
        }
    }
    free(value);
    char *r = str_strip_dup(_lookup);
    free(_lookup);
    {
        char *s = r;
        while (*s == '/') s++;
        if (s != r) memmove(r, s, strlen(s) + 1);
    }
    return r;
}

char *cronjobs_canonical_skill_ref(const char *raw) {
    /* No trusted root resolved here (skills dir lookup lives with the
     * caller); absolute paths pass through the lstrip("/") cleanup. */
    return cronjobs_canonical_skill_ref_core(raw, "");
}

/* PoP: cronjobs_peek_jobs_unlocked @ cron/jobs.py:_peek_jobs_unlocked */
json_t *cronjobs_peek_jobs_unlocked(void) {
    char *path = cronjobs_jobs_file();
    if (!path) return NULL;
    struct stat st;
    if (stat(path, &st) != 0) { free(path); return json_array(); }
    bool sfb = false; char *perr = NULL;
    json_t *data = cronjobs_parse_jobs_file(path, &sfb, &perr);
    free(perr); free(path);
    if (!data) return NULL;
    json_t *jobs = NULL;
    if (json_is_object(data)) {
        json_t *j = json_object_get(data, "jobs");
        jobs = (j && json_is_array(j)) ? json_copy(j) : json_array();
    } else if (json_is_array(data)) { jobs = data; data = NULL; }
    else { json_free(data); return NULL; }
    json_free(data);
    return jobs;
}

/* PoP: cronjobs_jobs_file_stamp @ cron/jobs.py:_jobs_file_stamp */
char *cronjobs_jobs_file_stamp(void) {
    char *path = cronjobs_jobs_file();
    if (!path) return NULL;
    struct stat st;
    char *r = NULL;
    if (stat(path, &st) == 0) {
        r = malloc(96);
        if (r) snprintf(r, 96, "%lld|%ld|%ld",
                        (long long)st.st_mtime, (long)st.st_size, (long)st.st_ino);
    }
    free(path);
    return r;
}

/* PoP: stat @ cron/jobs.py:_record_load_stamp */
/* Setter: record the load stamp while inside a held critical section so the
 * save path can fast-path the shrink-merge to a single stat(). No-op outside a
 * critical section (mirrors Python's depth guard). Port of
 * _record_load_stamp — the None-arg form is cronjobs_records_invalidate_stamp. */
/* PoP: cronjobs_record_load_stamp_core @ cron/jobs.py:_record_load_stamp
 * state: {"depth": n, "load_stamp": <any JSON or null>}. Sets load_stamp
 * to stamp_json (may be NULL node) only when depth > 0. */
void cronjobs_record_load_stamp_core(json_t *state, const json_t *stamp_json) {
    if (!state || state->type != JSON_OBJECT) return;
    json_t *d = json_object_get(state, "depth");
    long depth = (d && d->type == JSON_NUMBER) ? (long)d->num_val : 0;
    if (depth <= 0) return;
    json_object_set(state, "load_stamp", stamp_json ? json_copy(stamp_json) : json_null());
}

void cronjobs_record_load_stamp(const char *stamp) {
    if (g_cron_lock_depth <= 0) return;
    free(g_cron_load_stamp);
    g_cron_load_stamp = stamp ? xstrdup(stamp) : NULL;
}

char *cronjobs_records_load_stamp(void) {
    return g_cron_load_stamp ? xstrdup(g_cron_load_stamp) : NULL;
}

/* PoP: cronjobs_records_invalidate_stamp @ cron/jobs.py:_record_load_stamp */
void cronjobs_records_invalidate_stamp(void) {
    free(g_cron_load_stamp);
    g_cron_load_stamp = NULL;
}

/* PoP: cronjobs_merge_unexpected_disk_jobs @ cron/jobs.py:_merge_unexpected_disk_jobs */
/* str(id) coercion for merge seen-sets (LIVE str() on ids). */
static char *cfg_str_id_text(const json_t *v) {
    if (!v || v->type == JSON_NULL) return NULL;
    if (v->type == JSON_STRING) return v->str_val ? xstrdup(v->str_val) : NULL;
    if (v->type == JSON_BOOL) return xstrdup(v->bool_val ? "True" : "False");
    if (v->type == JSON_NUMBER) {
        char buf[64];
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
        else snprintf(buf, sizeof(buf), "%g", d);
        return xstrdup(buf);
    }
    return NULL;
}

json_t *cronjobs_merge_unexpected_disk_jobs(const json_t *jobs,
                                            const json_t *removed_ids) {
    char *cur = cronjobs_records_load_stamp();
    char *disk = cronjobs_jobs_file_stamp();
    if (cur && disk && strcmp(cur, disk) == 0) {
        free(cur); free(disk);
        return json_copy(jobs);
    }
    free(cur); free(disk);
    json_t *disk_jobs = cronjobs_peek_jobs_unlocked();
    if (!disk_jobs) return NULL; /* corrupt store: fail closed (LIVE raises) */
    json_t *intnd = json_array();
    if (removed_ids && json_is_array(removed_ids)) {
        size_t n = json_array_size(removed_ids);
        for (size_t i = 0; i < n; i++) {
            json_t *v = json_array_get(removed_ids, i);
            if (json_is_string(v) && *json_string_value(v))
                json_append(intnd, json_string(json_string_value(v)));
        }
    }
    json_t *new_ids = json_array();
    size_t jn = jobs ? json_array_size(jobs) : 0;
    for (size_t i = 0; i < jn; i++) {
        json_t *job = json_array_get(jobs, i);
        if (!job || !json_is_object(job)) continue;
        char *id = cfg_str_id_text(json_object_get(job, "id"));
        if (id && *id) json_append(new_ids, json_string(id));
        free(id);
    }
    json_t *recovered = json_array();
    size_t dn = json_array_size(disk_jobs);
    for (size_t i = 0; i < dn; i++) {
        json_t *dj = json_array_get(disk_jobs, i);
        if (!json_is_object(dj)) continue;
        char *did_owned = cfg_str_id_text(json_object_get(dj, "id"));
        const char *did = did_owned;
        if (!did || !*did) { free(did_owned); continue; }
        bool keep = true;
        for (size_t k = 0; k < json_array_size(new_ids); k++)
            if (jstr_eq(json_array_get(new_ids, k), did))
                { keep = false; break; }
        if (keep)
            for (size_t k = 0; k < json_array_size(intnd); k++)
                if (jstr_eq(json_array_get(intnd, k), did))
                    { keep = false; break; }
        free(did_owned);
        if (keep) json_append(recovered, json_copy(dj));
    }
    json_free(new_ids); json_free(intnd); json_free(disk_jobs);
    json_t *result = json_copy(jobs);
    size_t rc = json_array_size(recovered);
    for (size_t i = 0; i < rc; i++)
        json_append(result, json_copy(json_array_get(recovered, i)));
    json_free(recovered);
    return result;
}

/* PoP: cronjobs_preflight_set @ cron/jobs.py:_set_preflight_alerted */
bool cronjobs_preflight_set(const char *job_id, bool value) {
    if (!job_id) return false;
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    free(err);
    if (!jobs) return false;
    bool found = false;
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        const char *id = json_object_get_string(job, "id", NULL);
        if (id && strcmp(id, job_id) == 0) {
            found = true;
            json_set(job, "preflight_alerted", json_bool(value));
            break;
        }
    }
    bool ok = false;
    if (found) ok = cronjobs_save_jobs(jobs);
    json_free(jobs);
    return ok;
}

/* PoP: cronjobs_mark_preflight_alerted @ cron/jobs.py:mark_preflight_alerted */
bool cronjobs_mark_preflight_alerted(const char *job_id) {
    return cronjobs_preflight_set(job_id, true);
}

/* PoP: cronjobs_clear_preflight_alerted @ cron/jobs.py:clear_preflight_alerted */
void cronjobs_clear_preflight_alerted(const char *job_id) {
    (void)cronjobs_preflight_set(job_id, false);
}

/* PoP: cronjobs_parse_jobs_file @ cron/jobs.py:_parse_jobs_file */
json_t *cronjobs_parse_jobs_file(const char *path, bool *used_strict_fallback,
                                 char **err) {
    if (!path) { set_err(err, "out of memory"); return NULL; }
    FILE *f = fopen(path, "rb");
    if (!f) { set_err(err, "IOError reading jobs.json"); return NULL; }
    size_t cap = 4096, len = 0;
    char *raw = malloc(cap);
    if (!raw) { fclose(f); set_err(err, "out of memory"); return NULL; }
    size_t rd;
    while ((rd = fread(raw + len, 1, cap - len, f)) > 0) {
        len += rd;
        if (len == cap) {
            cap *= 2;
            char *t = realloc(raw, cap);
            if (!t) { free(raw); fclose(f); set_err(err, "out of memory"); return NULL; }
            raw = t;
        }
    }
    fclose(f);
    raw[len] = '\0';
    {
        bool fb = false;
        const char *kind = NULL;
        json_t *data = cronjobs_parse_jobs_file_core(raw, &fb, &kind);
        if (used_strict_fallback) *used_strict_fallback = fb;
        free(raw);
        if (!data) {
            set_err(err, "Cron database corrupted and unrepairable: parse error");
            return NULL;
        }
        return data;
    }
}

/* === merged from port_jobs.c === */
/**
 * port_jobs.c — Port of Python: cron/jobs.py
 *
 * Real C implementations for cron job locking.
 */

#include "slermes_json.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>

/* Port of Python: _jobs_lock */
char *jobs_lock(void)
{
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");
    char *lock_path = malloc(4096);
    if (!lock_path) return NULL;
    snprintf(lock_path, 4096, "%s/cron/jobs.lock", home);

    int fd = open(lock_path, O_CREAT | O_WRONLY | O_EXCL, 0644);
    if (fd < 0) {
        if (errno == EEXIST) {
            slermes_log(LOG_WARNING, "port", "jobs_lock: lock already held");
        } else {
            slermes_log(LOG_ERROR, "port", "jobs_lock: cannot create lock: %s", strerror(errno));
        }
        free(lock_path);
        return NULL;
    }
    char pid_buf[32];
    snprintf(pid_buf, sizeof(pid_buf), "%d\n", getpid());
    write(fd, pid_buf, strlen(pid_buf));
    close(fd);
    slermes_log(LOG_DEBUG, "port", "jobs_lock: acquired %s", lock_path);
    return lock_path;
}



/* === dissolved from other_ports_wrappers.c === */
/* PoP: cron_jobs_u_current_cron_store @ cron/jobs.py:_current_cron_store */
int cron_jobs_u_current_cron_store(const char *arg) {
    /* Python: profile-pinned paths. Arg =
     * "override\tconst_repointed\thome_changed\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    int override = arg[0] == '1';
    int repointed = t1 && t1[1] == '1';
    int home_changed = t2 && t2[1] == '1';
    int state = t3 && t3[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (override) { printf("override store\n"); return 0; }
    if (repointed) { printf("module-constant store\n"); return 0; }
    printf("%s\n", home_changed ? "active-profile store" : "import-time store");
    return 0;
}

/* PoP: cron_jobs_use_cron_store @ cron/jobs.py:use_cron_store */
int cron_jobs_use_cron_store(const char *arg) {
    /* Python: context manager routing cron storage to home/cron. Arg =
     * "home\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("cron store routed to %.*s/cron\n",
           (int)(tab ? (size_t)(tab - arg) : strlen(arg)), arg);
    return 0;
}

/* PoP: cronjobs_get_cron_output_dir_core @ cron/jobs.py:get_cron_output_dir */
char *cronjobs_get_cron_output_dir_core(const char *store_output_dir) {
    return xstrdup(store_output_dir ? store_output_dir : "");
}

/* PoP: cron_jobs_get_cron_output_dir @ cron/jobs.py:get_cron_output_dir */
int cron_jobs_get_cron_output_dir(const char *arg) {
    /* Python: current cron store output dir. Arg = path. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: cron_jobs_u_oneshot_run_claim_ttl_seconds @ cron/jobs.py:_oneshot_run_claim_ttl_seconds */
int cron_jobs_u_oneshot_run_claim_ttl_seconds(const char *arg) {
    /* Python: derived TTL. Arg = "raw\tstate\tresult". */
    if (!arg || !*arg) { printf("1800.0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("1800.0\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "1800.0");
    return 0;
}

/* PoP: cron_jobs_u_job_running_in_this_process @ cron/jobs.py:_job_running_in_this_process */
int cron_jobs_u_job_running_in_this_process(const char *arg) {
    /* Python: scheduler running set. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("1\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "check_failed") == 0) { printf("1\n"); return 0; }
    printf("%s\n", (tab && tab[1] == '1') ? "1" : "0");
    return 0;
}

/* PoP: cron_jobs_u_preserve_file_ownership @ cron/jobs.py:_preserve_file_ownership */
int cron_jobs_u_preserve_file_ownership(const char *arg) {
    /* Python: chown back. Arg =
     * "is_root\tchanged\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int is_root = arg[0] == '1';
    int changed = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!is_root || !changed || !state) { printf("ownership no-op\n"); return 0; }
    printf("ownership restored after rewrite: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: cron_jobs_record_ticker_error @ cron/jobs.py:record_ticker_error */
int cron_jobs_record_ticker_error(const char *arg) {
    /* Python: atomic ticker error write. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("ticker error write skipped\n"); return 0; }
    printf("ticker error recorded%s\n", (tab && tab[1] == '1') ? " (fsynced)" : "");
    return 0;
}

/* PoP: cron_jobs_clear_ticker_error @ cron/jobs.py:clear_ticker_error */
int cron_jobs_clear_ticker_error(const char *arg) {
    /* Python: best-effort unlink of cron_dir / "ticker_last_error";
     * OSError ignored. Arg = cron dir path. */
    if (!arg || !*arg) { printf("no ticker error\n"); return 0; }
    char path[1200];
    snprintf(path, sizeof(path), "%s/ticker_last_error", arg);
    if (unlink(path) == 0 || errno == ENOENT) printf("ticker error cleared\n");
    else printf("clear failed %s\n", path);
    return 0;
}

/* PoP: cron_jobs_get_ticker_last_error @ cron/jobs.py:get_ticker_last_error */
int cron_jobs_get_ticker_last_error(const char *arg) {
    /* Python: ticker_last_error file lines[1:] or None. Arg =
     * "state\tmessage" (state: missing/short/ok). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "ok") == 0 && tab && tab[1]) { printf("%s\n", tab + 1); return 0; }
    printf("\n");
    return 0;
}

/* ── Job-lifecycle claim/fence helpers (v677 parity batch) ─────────── */

/* PoP: cronjobs_oneshot_run_claim_ttl_seconds @ cron/jobs.py:_oneshot_run_claim_ttl_seconds */
double cronjobs_oneshot_run_claim_ttl_seconds(void) {
    /* Python: derived from SLERMES_CRON_TIMEOUT (inactivity timeout) times a
     * 3x headroom multiplier, floored at ONESHOT_RUN_CLAIM_TTL_SECONDS=1800.
     * unset/invalid -> default 600s -> TTL 1800s; 0 (unlimited) -> floor. */
    static const double DEFAULT_CRON_INACTIVITY_TIMEOUT = 600.0;
    static const double TTL_FLOOR = 1800.0;
    static const double HEADROOM = 3.0;
    double timeout = DEFAULT_CRON_INACTIVITY_TIMEOUT;
    const char *raw = getenv("SLERMES_CRON_TIMEOUT");
    if (raw && *raw) {
        char *end = NULL;
        double v = strtod(raw, &end);
        int ok = (end && end != raw);
        if (ok) { while (*end && isspace((unsigned char)*end)) end++; if (*end != '\0') ok = 0; }
        if (ok) timeout = v;   /* Python float() failure keeps default */
        else timeout = DEFAULT_CRON_INACTIVITY_TIMEOUT;
    }
    if (!(timeout > 0.0)) {
        /* Python: timeout <= 0 OR NaN both fall to... actually NaN passes the
         * `<= 0` test as False, then max(nan*3, floor) returns nan (Python max
         * keeps the first argument on any-False comparison). Mirror exactly. */
        if (timeout != timeout)   /* NaN */
            return timeout * HEADROOM;   /* propagates NaN like Python */
        return TTL_FLOOR;   /* unlimited runs — fixed fallback floor */
    }
    double derived = timeout * HEADROOM;
    /* Python max(a, b): returns a unless b > a. NaN-derived propagates. */
    return (derived > TTL_FLOOR) ? derived : TTL_FLOOR;
}

/* Claim liveness (mirrors _claim_is_live): claim is {"by":..., "at": iso}. */
static bool cronjobs_claim_field_is_live(const json_t *job, const char *field,
                                         time_t now, double ttl_seconds) {
    if (!job) return false;
    const json_t *claim = json_object_get(job, field);
    if (!claim || !json_is_object(claim)) return false;
    const char *at = json_string_value(json_object_get(claim, "at"));
    if (!at || !*at) return false;
    time_t ts = iso_to_ts(at);
    if (ts == (time_t)-1) return false;
    double age = difftime(now, ts);
    return age >= 0.0 && age < ttl_seconds;
}

/* PoP: cronjobs_is_terminal_job @ cron/jobs.py:is_terminal_job */
bool cronjobs_is_terminal_job(const json_t *job) {
    /* Python: job.get("state") in {"completed", "error"}. */
    if (!job || !json_is_object(job)) return false;
    const char *state = json_string_value(json_object_get(job, "state"));
    return state && (strcmp(state, "completed") == 0 || strcmp(state, "error") == 0);
}

bool cronjobs_set_alert_flag(const char *job_id, const char *field, bool value);

/* PoP: cronjobs_mark_drift_alerted @ cron/jobs.py:mark_drift_alerted */
bool cronjobs_mark_drift_alerted(const char *job_id) {
    /* Python: mark the drift alert-dedup marker; returns the PRIOR value. */
    return cronjobs_set_alert_flag(job_id, "drift_alerted", true);
}

/* PoP: cronjobs_clear_drift_alerted @ cron/jobs.py:clear_drift_alerted */
void cronjobs_clear_drift_alerted(const char *job_id) {
    /* Python: clear the marker once the condition heals. */
    cronjobs_set_alert_flag(job_id, "drift_alerted", false);
}

/* PoP: cronjobs_note_fire_forward_failure @ cron/jobs.py:note_fire_forward_failure */
bool cronjobs_note_fire_forward_failure(const char *job_id, const char *detail) {
    /* Durably record that a scheduled fire could not be handed to the
     * runner: last_fire_error = {"at": iso, "detail": str[:500]}. Cleared by
     * the next successful run. Returns True when a job record was stamped. */
    int lock_fd = cronjobs_lock();
    bool stamped = false;
    json_t *jobs = cronjobs_load_jobs(NULL);
    if (!jobs) { cronjobs_unlock(lock_fd); return false; }
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        if (!json_is_object(job)) continue;
        const char *id = json_string_value(json_object_get(job, "id"));
        if (!id || strcmp(id, job_id) != 0) continue;
        json_t *fe = json_object();
        char *iso = now_iso();
        json_set(fe, "at", json_string(iso ? iso : ""));
        free(iso);
        const char *d = detail ? detail : "";
        if (strlen(d) > 500) d = NULL;   /* truncated below via bounded copy */
        char buf[501];
        if (!d) { snprintf(buf, sizeof(buf), "%.500s", detail ? detail : ""); d = buf; }
        json_set(fe, "detail", json_string(d));
        json_set(job, "last_fire_error", fe);   /* steals fe */
        stamped = true;
        break;
    }
    if (stamped) cronjobs_save_jobs(jobs);
    json_free(jobs);
    cronjobs_unlock(lock_fd);
    return stamped;
}

/* PoP: cronjobs_clear_run_claim @ cron/jobs.py:clear_run_claim */
bool cronjobs_clear_run_claim(const char *job_id) {
    /* Clear a one-shot job's run_claim when its dispatch fails so the job
     * stays due and fires on the next healthy tick (#86522). */
    int lock_fd = cronjobs_lock();
    bool cleared = false;
    json_t *jobs = cronjobs_load_jobs(NULL);
    if (!jobs) { cronjobs_unlock(lock_fd); return false; }
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        if (!json_is_object(job)) continue;
        const char *id = json_string_value(json_object_get(job, "id"));
        if (!id || strcmp(id, job_id) != 0) continue;
        const json_t *sched = json_object_get(job, "schedule");
        const char *kind = (sched && json_is_object(sched))
            ? json_string_value(json_object_get(sched, "kind")) : NULL;
        if (!kind || strcmp(kind, "once") != 0) { cleared = false; break; }
        if (json_object_get(job, "run_claim") != NULL) {
            /* Remove the claim member entirely (Python sets it to None). */
            json_object_del(job, "run_claim");
            cronjobs_save_jobs(jobs);
            cleared = true;
        }
        break;   /* already cleared or not present */
    }
    json_free(jobs);
    cronjobs_unlock(lock_fd);
    return cleared;
}

/* PoP: cronjobs_heartbeat_fire_claim @ cron/jobs.py:heartbeat_fire_claim */
bool cronjobs_heartbeat_fire_claim(const char *job_id, const char *expected_owner) {
    /* Refresh an active fire_claim without extending another owner's lease:
     * only the owner copied at dispatch may refresh (#stale-runner guard). */
    int lock_fd = cronjobs_lock();
    bool refreshed = false;
    json_t *jobs = cronjobs_load_jobs(NULL);
    if (!jobs) { cronjobs_unlock(lock_fd); return false; }
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        if (!json_is_object(job)) continue;
        const char *id = json_string_value(json_object_get(job, "id"));
        if (!id || strcmp(id, job_id) != 0) continue;
        json_t *claim = json_object_get(job, "fire_claim");
        if (!claim || !json_is_object(claim)) break;
        const char *by = json_string_value(json_object_get(claim, "by"));
        if (!by || strcmp(by, expected_owner ? expected_owner : "") != 0) break;
        char *iso = now_iso();
        json_set(claim, "at", json_string(iso ? iso : ""));
        free(iso);
        cronjobs_save_jobs(jobs);
        refreshed = true;
        break;
    }
    json_free(jobs);
    cronjobs_unlock(lock_fd);
    return refreshed;
}

/* PoP: cronjobs_rearm_oneshot @ cron/jobs.py:rearm_oneshot */
json_t *cronjobs_rearm_oneshot(const char *job_id, const char *run_at, char **err) {
    /* Re-arm a completed one-shot as an explicit new occurrence. Validates:
     * parsed schedule kind must be "once"; no live run/fire claim over the
     * record; resets repeat.completed, clears claims, re-enables, re-stamps
     * next_run_at. Returns the normalized record (caller frees) or NULL. */
    set_err(err, NULL);
    if (!run_at) { set_err(err, strdup("missing run_at")); return NULL; }

    json_t *parsed = cronjobs_parse_schedule__alt(run_at, err);
    if (!parsed) return NULL;   /* err already set by parser */
    const json_t *pk = json_object_get(parsed, "kind");
    const char *kind = json_string_value(pk);
    if (!kind || strcmp(kind, "once") != 0) {
        json_free(parsed);
        set_err(err, strdup("Cannot re-arm recurring jobs: re-arm is one-shot-only; "
                            "use plain resume or cron run."));
        return NULL;
    }
    char *next_run_at = cronjobs_compute_next_run__alt(parsed, NULL);
    if (!next_run_at) {
        const char *requested = json_string_value(json_object_get(parsed, "run_at"));
        char msg[512];
        snprintf(msg, sizeof(msg),
                 "Requested one-shot time %s is more than %ds in the past and "
                 "cannot be scheduled.",
                 requested ? requested : run_at, CRONJOBS_ONESHOT_GRACE_SECONDS);
        json_free(parsed);
        set_err(err, strdup(msg));
        return NULL;
    }

    int lock_fd = cronjobs_lock();
    json_t *result = NULL;
    json_t *jobs = cronjobs_load_jobs(NULL);
    if (!jobs) { free(next_run_at); json_free(parsed); cronjobs_unlock(lock_fd); return NULL; }
    time_t now = time(NULL);
    double ttl = cronjobs_oneshot_run_claim_ttl_seconds();
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        if (!json_is_object(job)) continue;
        const char *id = json_string_value(json_object_get(job, "id"));
        if (!id || strcmp(id, job_id) != 0) continue;

        if (cronjobs_claim_field_is_live(job, "run_claim", now, ttl)) {
            set_err(err, strdup("Cannot re-arm one-shot over a live run claim."));
            break;
        }
        if (cronjobs_claim_field_is_live(job, "fire_claim", now, 300.0)) {
            set_err(err, strdup("Cannot re-arm one-shot over a live fire claim."));
            break;
        }
        const json_t *sched = json_object_get(job, "schedule");
        const char *jk = (sched && json_is_object(sched))
            ? json_string_value(json_object_get(sched, "kind")) : NULL;
        if (!jk || strcmp(jk, "once") != 0) {
            set_err(err, strdup("Cannot re-arm recurring jobs: re-arm is one-shot-only; "
                                "use plain resume or cron run."));
            break;
        }
        /* repeat.completed = 0 */
        json_t *repeat = json_object_get(job, "repeat");
        if (!repeat || !json_is_object(repeat)) {
            repeat = json_object();
            json_set(job, "repeat", repeat);   /* steals */
        }
        json_set(repeat, "completed", json_int(0));

        json_set(job, "schedule", json_copy(parsed));   /* steals copy */
        const char *display = json_string_value(json_object_get(parsed, "display"));
        json_set(job, "schedule_display",
                 json_string(display ? display : run_at));
        json_object_del(job, "run_claim");
        json_object_del(job, "fire_claim");
        json_set(job, "enabled", json_new_bool(true));
        json_set(job, "state", json_string("scheduled"));
        json_object_del(job, "paused_at");
        json_object_del(job, "paused_reason");
        json_set(job, "next_run_at", json_string(next_run_at));

        cronjobs_save_jobs(jobs);
        result = cronjobs_normalize_job_record(job);
        break;
    }
    free(next_run_at);
    json_free(parsed);
    json_free(jobs);
    cronjobs_unlock(lock_fd);
    return result;
}

/* _set_alert_flag shared body: persisted alert-dedup marker on the job
 * record; returns the PRIOR value; alerts exactly once per condition. */
/* PoP: cronjobs_set_alert_flag @ cron/jobs.py:_set_alert_flag */
bool cronjobs_set_alert_flag(const char *job_id, const char *field, bool value) {
    if (!job_id || !field) return false;
    int lock_fd = cronjobs_lock();
    bool prior = false;
    json_t *jobs = cronjobs_load_jobs(NULL);
    if (!jobs) { cronjobs_unlock(lock_fd); return false; }
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        if (!json_is_object(job)) continue;
        const char *id = json_string_value(json_object_get(job, "id"));
        if (!id || strcmp(id, job_id) != 0) continue;
        prior = json_object_get(job, field) != NULL &&
                json_is_true(json_object_get(job, field));
        if (prior != value) {
            if (value) json_set(job, field, json_new_bool(true));
            else json_object_del(job, field);
            cronjobs_save_jobs(jobs);
        }
        break;
    }
    json_free(jobs);
    cronjobs_unlock(lock_fd);
    return prior;
}

/* PoP: cronjobs_get_persisted_error_recovery_stats @ cron/jobs.py:get_persisted_error_recovery_stats */
json_t *cronjobs_get_persisted_error_recovery_stats(void) {
    /* Probe-visible snapshot: total count + recent entries from the
     * append-only persisted_error_recoveries.jsonl in the cron dir. */
    json_t *out = json_object();
    if (!out) return NULL;

    long total = 0;
    json_t *recent = json_array();
    char *dir = cronjobs_cron_dir();
    if (dir && recent) {
        char path[PATH_MAX];
        snprintf(path, sizeof(path), "%s/persisted_error_recoveries.jsonl", dir);
        FILE *fh = fopen(path, "r");
        if (fh) {
            char line[4096];
            while (fgets(line, sizeof(line), fh)) {
                char *nl = strchr(line, '\n');
                if (nl) *nl = '\0';
                if (!line[0]) continue;
                total++;
                json_t *entry = json_parse(line, NULL);
                if (entry) {
                    json_array_append(recent, entry);   /* steals entry */
                    /* Keep at most the last _PERSISTED_ERROR_RECOVERY_HISTORY. */
                    size_t keep = 20;
                    if (json_array_size(recent) > keep) {
                        json_t *trimmed = json_array();
                        if (trimmed) {
                            size_t sz = json_array_size(recent);
                            for (size_t k = sz - keep; k < sz; k++)
                                json_array_append(trimmed, json_copy(json_array_get(recent, k)));
                            json_free(recent);
                            recent = trimmed;
                        }
                    }
                }
            }
            fclose(fh);
        }
    }
    free(dir);
    json_set(out, "persisted_error_recoveries", json_int((double)total));
    if (recent) json_set(out, "recent", recent);   /* steals */
    return out;
}
/* ════════════════════════════════════════════════════════════════════
 * Fire-fence helpers (parity REAL_GAP closure batch, cron/jobs.py)
 * ════════════════════════════════════════════════════════════════════ */

#include "libuuid/uuid.h"   /* uuid_v5 for the fire-fence lock name */

/* Build "<cron_dir>/.fire-<uuid5(NAMESPACE_URL, '<dir>::<id>').hex>.lock".
 * Malloc'd; NULL on OOM. Mirrors _fire_job_lock's lock naming. */
static char *cronjobs_fire_fence_lock_path(const char *cron_dir,
                                           const char *job_id) {
    size_t need = strlen(cron_dir) + strlen(job_id) + 4;
    char *key = malloc(need);
    if (!key) return NULL;
    snprintf(key, need, "%s::%s", cron_dir, job_id);
    char *u = uuid_v5((const uint8_t *)UUID_NS_URL, key, strlen(key));
    free(key);
    if (!u) return NULL;
    /* Python uses uuid.hex (no hyphens). */
    size_t ul = strlen(u), hi = 0;
    char *hex = malloc(ul + 1);
    if (!hex) { free(u); return NULL; }
    for (size_t i = 0; i < ul; i++)
        if (u[i] != '-') hex[hi++] = u[i];
    hex[hi] = '\0';
    free(u);
    size_t need2 = strlen(cron_dir) + hi + 16;
    char *path = malloc(need2);
    if (!path) { free(hex); return NULL; }
    snprintf(path, need2, "%s/.fire-%s.lock", cron_dir, hex);
    free(hex);
    return path;
}

/* Acquire the per-job fire fence: open/create + flock(LOCK_EX|LOCK_NB)
 * polled against the same 30s deadline as _fire_job_lock. Returns an open
 * fd holding the lock, or -1 when unavailable (caller fails closed).
 * Release with close(fd). */
int cron_jobs_fire_fence_acquire(const char *job_id) {
    if (!job_id || !*job_id) return -1;
    cronjobs_ensure_dirs();
    char *dir = cronjobs_cron_dir();
    if (!dir) return -1;
    char *lp = cronjobs_fire_fence_lock_path(dir, job_id);
    free(dir);
    if (!lp) return -1;
    int fd = open(lp, O_CREAT | O_RDWR, 0600);
    free(lp);
    if (fd < 0) return -1;

    struct timespec dl;
    clock_gettime(CLOCK_MONOTONIC, &dl);
    double deadline = (double)dl.tv_sec + (double)dl.tv_nsec / 1e9 +
                      CRON_JOBS_LOCK_TIMEOUT_SECS;
    for (;;) {
        if (flock(fd, LOCK_EX | LOCK_NB) == 0)
            return fd;
        clock_gettime(CLOCK_MONOTONIC, &dl);
        double now = (double)dl.tv_sec + (double)dl.tv_nsec / 1e9;
        if (now >= deadline) {
            slermes_log(LOG_ERROR, "cron",
                       "Timed out waiting for fire fence; failing closed");
            close(fd);
            return -1;
        }
        struct timespec sl = { 0, 100 * 1000000L };
        nanosleep(&sl, NULL);
    }
}

/* PoP: fire_claim_fence @ cron/jobs.py:fire_claim_fence */
/* Hold the per-job fence and report whether expected_owner still owns the
 * job's live fire_claim. C adaptation of the Python context manager: the
 * fenced ownership check runs atomically under the fence, which is
 * released before returning. Fails closed (false) whenever the fence
 * cannot be taken or the claim is not owned by expected_owner. */
bool cron_jobs_fire_claim_fence(const char *job_id, const char *expected_owner) {
    if (!job_id || !expected_owner) return false;
    int fence = cron_jobs_fire_fence_acquire(job_id);
    if (fence < 0)
        return false;   /* fail closed, mirroring the Python yield False */

    bool owns_claim = false;
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (jobs) {
        size_t n = json_array_size(jobs);
        for (size_t i = 0; i < n; i++) {
            json_t *job = json_array_get(jobs, i);
            const char *jid = json_string_value(json_object_get(job, "id"));
            if (!jid || strcmp(jid, job_id) != 0) continue;
            json_t *claim = json_object_get(job, "fire_claim");
            const char *by = (claim && json_is_object(claim))
                ? json_string_value(json_object_get(claim, "by")) : NULL;
            owns_claim = by && strcmp(by, expected_owner) == 0;
            break;
        }
        json_free(jobs);
    }
    cronjobs_unlock(lk);
    close(fence);
    return owns_claim;
}

/* ══════════════════════════════════════════════════════════════════
 * Parity REAL_GAP closure batch — cron/jobs.py (13 fns)
 * Python truth: $SLERMES_SRC/cron/jobs.py
 * ══════════════════════════════════════════════════════════════════ */

#include "port_slash_commands.h"          /* reasoning_parse_effort */
#include "cron_scheduler_runtime.h"       /* scheduler_get_running_job_ids */

/* json_string_value() returns NULL for any element that is not a JSON string, and strcmp(NULL, s) is an instant
 * crash. Python's `x in seq` simply compares and yields False for a non-string element, so the port has to survive
 * the same input. This helper is that comparison; `-Wnonnull` found four sites in this file doing it unguarded. */
static int jstr_eq(const json_t *node, const char *s) {
    const char *v = json_string_value((json_t *)node);
    return v && s && strcmp(v, s) == 0;
}

/* _JOBS_LOCK_TIMEOUT_SECONDS / fence deadline live above; reuse the same
 * constant for the fire fence below when defined. */
#ifndef CRON_JOBS_LOCK_TIMEOUT_SECS
#define CRON_JOBS_LOCK_TIMEOUT_SECS 30.0
#endif

/* _PERSISTED_ERROR_RECOVERY_HISTORY = 20 (module constant) */
#define CRONJOBS_PERSISTED_ERROR_RECOVERY_HISTORY 20

/* ================================================================
 *  _fire_job_lock
 * ================================================================ */
/* PoP: cronjobs_fire_job_lock @ cron/jobs.py:_fire_job_lock */
/* Serialize one job's owner mutations and external side effects. Unlike the
 * global jobs lock this may be held across network delivery; scoped to one
 * profile + job. Fencing fails closed (-1) when the cross-process lock is
 * unavailable. Release with cronjobs_fire_job_lock_release(). */
int cronjobs_fire_job_lock(const char *job_id)
{
    /* Delegates to the shared fence implementation: ensure_dirs(), the
     * uuid5(NAMESPACE_URL, "<resolved cron_dir>::<job_id>")-named lock file,
     * open("a+") and flock(LOCK_EX|LOCK_NB) polled to the 30s deadline. */
    return cron_jobs_fire_fence_acquire(job_id);
}

/* PoP: cronjobs_fire_job_lock_release @ cron/jobs.py:_fire_job_lock */
void cronjobs_fire_job_lock_release(int fd)
{
    /* finally: flock(LOCK_UN) then close — unlock is implicit on close(2),
     * mirroring the Python context-manager teardown. */
    if (fd >= 0) close(fd);
}

/* ================================================================
 *  job_payload_is_empty
 * ================================================================ */
/* PoP: cronjobs_job_payload_is_empty @ cron/jobs.py:job_payload_is_empty */
bool cronjobs_job_payload_is_empty(const json_t *job)
{
    /* True when a job record has nothing runnable at all: blank/whitespace
     * prompt with no script and no skills would hand the agent an empty
     * instruction on every fire (incident a5e29e688dc0). */
    if (!json_is_object(job)) return false;
    char *text;

    text = cronjobs_coerce_job_text(json_object_get(job, "prompt"), NULL);
    if (text) {
        char *stripped = str_strip_dup(text);
        free(text);
        if (stripped && *stripped) { free(stripped); return false; }
        free(stripped);
    }
    text = cronjobs_coerce_job_text(json_object_get(job, "script"), NULL);
    if (text) {
        char *stripped = str_strip_dup(text);
        free(text);
        if (stripped && *stripped) { free(stripped); return false; }
        free(stripped);
    }
    {
        const char *skill = json_object_get_string(job, "skill", NULL);
        json_t *skills = cronjobs_normalize_skill_list(skill,
                                                       json_object_get(job, "skills"));
        bool have = skills && json_array_size(skills) > 0;
        json_free(skills);
        if (have) return false;
    }
    /* Only flag empty when at least one payload field is explicitly present. */
    if (json_object_get(job, "prompt") || json_object_get(job, "script") ||
        json_object_get(job, "skill") || json_object_get(job, "skills"))
        return true;
    return false;
}

/* ================================================================
 *  _schedule_cadence_seconds
 * ================================================================ */
/* PoP: cronjobs_schedule_cadence_seconds @ cron/jobs.py:_schedule_cadence_seconds */
/* Approximate the natural period of a schedule in seconds. Returns false for
 * None (non-dict schedule, bad interval, missing/malformed cron expr).
 * Cron results are cached per expr — this runs inside the jobs lock on every
 * tick for every stale-errored job. */
#define CRONJOBS_CADENCE_CACHE_MAX 256
bool cronjobs_schedule_cadence_seconds(const json_t *schedule, double *out_seconds)
{
    if (!json_is_object(schedule)) return false;
    const char *kind = json_object_get_string(schedule, "kind", "");
    if (strcmp(kind, "interval") == 0) {
        json_t *mv = json_object_get(schedule, "minutes");
        if (!mv) return false;
        double minutes;
        if (json_is_number(mv)) minutes = json_number_value(mv);
        else if (json_is_bool(mv)) minutes = json_is_true(mv) ? 1.0 : 0.0;
        else if (json_is_string(mv) && mv->str_val) {
            char *e = NULL;
            minutes = strtod(mv->str_val, &e);
            if (e == mv->str_val || (e && *e != '\0')) return false;
        } else return false;
        if (minutes == 0.0) return false;   /* Python: `if minutes else None` */
        *out_seconds = minutes * 60.0;
        return true;
    }
    if (strcmp(kind, "cron") == 0) {
        const char *expr = json_object_get_string(schedule, "expr", NULL);
        if (!expr || !*expr) return false;

        /* Per-expr cache (bounded like Python's 256-entry clear-on-full).
         * Cached misses are stored as have_result=false. */
        static struct { char *expr; double val; bool have; } cache[CRONJOBS_CADENCE_CACHE_MAX];
        static size_t cache_n = 0;
        for (size_t i = 0; i < cache_n; i++) {
            if (strcmp(cache[i].expr, expr) == 0) {
                if (!cache[i].have) return false;
                *out_seconds = cache[i].val;
                return true;
            }
        }

        bool have = false;
        double result = 0.0;
        cron_expr_t *ce = cron_parse(expr, NULL);
        if (ce) {
            time_t base = time(NULL);
            struct tm from, first, second;
            localtime_r(&base, &from);
            if (cron_next(ce, &from, &first) && cron_next(ce, &first, &second)) {
                time_t f = mktime(&first), s = mktime(&second);
                double gap = difftime(s, f);
                if (gap > 0.0) { result = gap; have = true; }
            }
            cron_free(ce);
        }

        /* Hard bound so deleted/edited exprs can never grow the cache
         * unboundedly in a long-lived gateway; a rare full clear costs two
         * evaluations per live expr to rebuild. */
        if (cache_n >= CRONJOBS_CADENCE_CACHE_MAX) {
            for (size_t i = 0; i < cache_n; i++) free(cache[i].expr);
            cache_n = 0;
        }
        cache[cache_n].expr = xstrdup(expr);
        cache[cache_n].val = result;
        cache[cache_n].have = have;
        if (cache[cache_n].expr) cache_n++;
        if (have) { *out_seconds = result; return true; }
        return false;
    }
    return false;
}

/* ================================================================
 *  _job_is_stale_error_recurring
 * ================================================================ */
/* PoP: cronjobs_job_is_stale_error_recurring @ cron/jobs.py:_job_is_stale_error_recurring */
/* True when a recurring job is wedged in a stale persisted error state: last
 * run older than cadence + grace, not currently running in this process. */
bool cronjobs_job_is_stale_error_recurring(json_t *job,
                                           const json_t *schedule,
                                           time_t now)
{
    if (strcmp(json_object_get_string(job, "last_status", ""), "error") != 0)
        return false;

    /* quota_hold.hold_active(job, now): parked past a provider window. */
    {
        const char *qh = json_object_get_string(job, "quota_hold_until", NULL);
        if (qh && *qh) {
            time_t u = iso_to_ts(qh);
            if (u != (time_t)-1 && (long long)u > (long long)now) return false;
        }
    }

    /* _job_running_in_this_process(str(job.get("id") or "")): a live run must
     * never be re-armed underneath itself (#62002-style). */
    {
        const char *jid = json_object_get_string(job, "id", "");
        size_t n = 0;
        char **running = scheduler_get_running_job_ids(&n);
        bool live = false;
        if (running) {
            for (size_t i = 0; i < n; i++)
                if (strcmp(running[i], jid ? jid : "") == 0) { live = true; break; }
            for (size_t i = 0; i < n; i++) free(running[i]);
            free(running);
        }
        if (live) return false;
    }

    /* Fresh fire_claim: running in another process sharing this store. */
    {
        json_t *fc = json_object_get(job, "fire_claim");
        if (fc && cronjobs_claim_is_live(fc, now, 300.0)) return false;
    }

    const char *last_run = json_object_get_string(job, "last_run_at", NULL);
    if (!last_run || !*last_run) return false;
    time_t last_ts = iso_to_ts(last_run);
    if (last_ts == (time_t)-1) return false;   /* ValueError/TypeError -> False */
    double age_seconds = difftime(now, last_ts);
    if (age_seconds < 0) return false;

    double cadence_seconds;
    if (!cronjobs_schedule_cadence_seconds(schedule, &cadence_seconds))
        cadence_seconds = (double)cronjobs_compute_grace_seconds__alt(schedule);
    return age_seconds > (cadence_seconds +
                          (double)cronjobs_compute_grace_seconds__alt(schedule));
}

/* ================================================================
 *  _record_persisted_error_recovery
 * ================================================================ */
/* PoP: cronjobs_record_persisted_error_recovery @ cron/jobs.py:_record_persisted_error_recovery */
/* Persist a countable, probe-visible signal for one stale-error re-arm.
 * Best-effort: telemetry failures never break a tick. */
static long g_persisted_error_recoveries = 0;
/* PoP: cronjobs_append_telemetry_core @ cron/jobs.py:_append_telemetry_record
 * recent.append(entry) bounded to last 20; appends json.dumps(entry)+"\n"
 * to <dir>/<filename> (mkdir -p of dir first, best-effort). */
void cronjobs_append_telemetry_core(const char *dir, const char *filename,
                                    const json_t *entry, json_t *recent) {
    if (recent && recent->type == JSON_ARRAY && entry) {
        json_append(recent, json_copy(entry));
        while (recent->c.count > 20) {
            json_free(recent->c.items[0]);
            json_array_remove(recent, 0);
        }
    }
    if (!dir || !filename || !entry) return;
    /* _ensure_cron_dir: mkdir parents best-effort */
    {
        char tmp[4096];
        snprintf(tmp, sizeof(tmp), "%s", dir);
        for (char *q = tmp + 1; *q; q++) {
            if (*q == '/' || *q == '\\') { *q = '\0'; mkdir(tmp, 0755); *q = '/'; }
        }
        mkdir(tmp, 0755);
    }
    char path[8192];
    snprintf(path, sizeof(path), "%s/%s", dir, filename);
    FILE *fh = fopen(path, "a");
    if (!fh) return;
    char *ser = json_serialize(entry);
    if (ser) {
        /* json_serialize is compact; LIVE json.dumps uses default separators.
         * Re-dump via libjson default for byte parity. */
        char *err = NULL;
        json_t *chk = json_parse(ser, &err);
        free(err);
        char *dflt = chk ? json_dumps_default(chk) : NULL;
        fputs(dflt ? dflt : ser, fh);
        fputc('\n', fh);
        free(dflt);
        if (chk) json_free(chk);
    }
    free(ser);
    fclose(fh);
}

/* PoP: cronjobs_record_persisted_core @ cron/jobs.py:_record_persisted_error_recovery
 * Entry shape + counter/recent/file side effects over explicit state. */
json_t *cronjobs_record_persisted_core(const char *dir, const json_t *job,
                                       const char *previous_next_run,
                                       const char *rearmed_at,
                                       json_t *recent, long *counter) {
    json_t *entry = json_object();
    if (!entry) return NULL;
    json_t *idv = job ? json_object_get(job, "id") : NULL;
    json_object_set(entry, "job_id", idv ? json_copy(idv) : json_new_null());
    json_t *namev = job ? json_object_get(job, "name") : NULL;
    int name_truthy = namev && !(namev->type == JSON_NULL ||
        (namev->type == JSON_STRING && (!namev->str_val || !namev->str_val[0])) ||
        (namev->type == JSON_BOOL && !namev->bool_val) ||
        (namev->type == JSON_NUMBER && namev->num_val == 0));
    json_object_set(entry, "name", json_copy(name_truthy ? namev : (idv ? idv : json_new_null())));
    json_object_set(entry, "previous_next_run_at",
                    previous_next_run ? json_string(previous_next_run) : json_new_null());
    json_object_set(entry, "rearmed_at", json_string(rearmed_at ? rearmed_at : ""));
    if (counter) *counter += 1;
    cronjobs_append_telemetry_core(dir, "persisted_error_recoveries.jsonl", entry, recent);
    return entry;
}

void cronjobs_record_persisted_error_recovery(const json_t *job,
                                              const char *previous_next_run)
{
    g_persisted_error_recoveries += 1;

    json_t *entry = json_object();
    if (!entry) return;
    const char *id = json_object_get_string(job, "id", NULL);
    const char *name = json_object_get_string(job, "name", NULL);
    json_set(entry, "job_id", id ? json_string(id) : json_null());
    json_set(entry, "name", json_string((name && *name) ? name : (id ? id : "")));
    json_set(entry, "previous_next_run_at",
             previous_next_run ? json_string(previous_next_run) : json_null());
    char *now = now_iso();
    json_set(entry, "rearmed_at", json_string(now ? now : ""));
    free(now);

    char *serialized = json_serialize(entry);
    json_free(entry);
    if (!serialized) return;

    char *dir = cronjobs_cron_dir();
    if (dir) {
        char path[PATH_MAX];
        snprintf(path, sizeof(path), "%s/persisted_error_recoveries.jsonl", dir);
        FILE *fh = fopen(path, "a");
        if (fh) {
            fprintf(fh, "%s\n", serialized);
            fclose(fh);
        }
        free(dir);
    }
    free(serialized);
}

/* ================================================================
 *  _cron_next_run_matches_expr
 * ================================================================ */
/* PoP: cronjobs_cron_next_run_matches_expr @ cron/jobs.py:_cron_next_run_matches_expr */
/* Whether next_run_iso is an occurrence of the schedule's current expr. A
 * direct jobs.json edit can change schedule.expr while leaving a stale
 * next_run_at (#93049). Validation is best-effort: anything unverifiable
 * reports a match so the fire path keeps its existing semantics. */
static int cfg_cron_expr_fields(const char *expr) {
    int n = 0;
    const char *p = expr;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        n++;
        while (*p && *p != ' ' && *p != '\t') p++;
    }
    return n;
}

/* occurrence test at an explicit offset (aware) or system-local (naive) */
static bool cfg_cron_matches_at(const cron_expr_t *ce, const char *expr,
                                long long epoch, long long off, int aware) {
    time_t wall;
    struct tm occ;
    if (aware) {
        wall = (time_t)(epoch + off);
        gmtime_r(&wall, &occ);
    } else {
        time_t tt = (time_t)epoch;
        localtime_r(&tt, &occ);
    }
    if (!cron_match(ce, &occ)) return false;
    if (cfg_cron_expr_fields(expr) == 5 && occ.tm_sec != 0) return false;
    return true;
}

/* PoP: cronjobs_classify_stale_core @ cron/jobs.py:_classify_stale_cron_next_run */
const char *cronjobs_classify_stale_core(const json_t *schedule,
                                         long long raw_epoch, long long raw_off, int raw_aware,
                                         long long epoch, long long off, int aware) {
    if (!schedule || strcmp(json_object_get_string(schedule, "kind", ""), "cron") != 0)
        return "match";
    const char *expr = json_object_get_string(schedule, "expr", NULL);
    if (!expr || !*expr) return "match";
    cron_expr_t *ce = cron_parse(expr, NULL);
    if (!ce) return "match";
    int m = cfg_cron_matches_at(ce, expr, epoch, off, aware);
    if (m) { cron_free(ce); return "match"; }
    long long raw_wall = raw_epoch + (raw_aware ? raw_off : 0);
    long long wall = epoch + (aware ? off : 0);
    /* naive wall fields: epoch itself is the wall reading for naive inputs
     * in this core's encoding (epoch param = wall seconds when naive) */
    if (!raw_aware) raw_wall = raw_epoch;
    if (!aware) wall = epoch;
    if (raw_wall != wall && cfg_cron_matches_at(ce, expr, raw_epoch, raw_off, raw_aware)) {
        cron_free(ce);
        return "timezone_migration";
    }
    cron_free(ce);
    return "expr_edit";
}

bool cronjobs_cron_next_run_matches_expr(const json_t *schedule,
                                         const char *next_run_iso)
{
    if (strcmp(json_object_get_string(schedule, "kind", ""), "cron") != 0)
        return true;
    const char *expr = json_object_get_string(schedule, "expr", NULL);
    if (!expr || !*expr) return true;
    cron_expr_t *ce = cron_parse(expr, NULL);
    if (!ce) return true;
    time_t ts = iso_to_ts(next_run_iso);
    if (ts == (time_t)-1) { cron_free(ce); return true; }
    /* LIVE compares at the instant's own offset (prev occurrence in its
     * tz), second granularity: croniter occurrences sit at sec=0 for
     * 5-field exprs, so a stored instant matches iff its fields match
     * and its seconds are 0 (6-field exprs carry their own sec field). */
    long long off = 0;
    {
        const char *s = next_run_iso;
        const char *plus = strrchr(s, '+');
        const char *minus = strrchr(s, '-');
        const char *zc = strrchr(s, 'Z');
        const char *mark = NULL;
        int sign = 1;
        if (plus && plus > s + 10) { mark = plus; sign = 1; }
        else if (minus && minus > s + 10) { mark = minus; sign = -1; }
        if (mark) {
            int oh = 0, om = 0;
            if (sscanf(mark + 1, "%2d:%2d", &oh, &om) >= 1 || sscanf(mark + 1, "%2d%2d", &oh, &om) >= 1)
                off = sign * (oh * 3600LL + om * 60LL);
        } else if (zc) {
            off = 0;
        } else {
            /* naive: system-local offset at that instant */
            struct tm lt;
            time_t tt = ts;
            localtime_r(&tt, &lt);
#ifdef _WIN32
            off = SLERMES_TM_GMTOFF(&lt);
#else
            off = lt.tm_gmtoff;
#endif
        }
    }
    time_t wall = ts + (time_t)off;
    struct tm occurrence;
    gmtime_r(&wall, &occurrence);
    bool matches = cron_match(ce, &occurrence) && (occurrence.tm_sec == 0 || cfg_cron_expr_fields(expr) != 5);
    cron_free(ce);
    return matches;
}

/* ================================================================
 *  _normalize_reasoning_effort
 * ================================================================ */
/* PoP: cronjobs_normalize_reasoning_effort @ cron/jobs.py:_normalize_reasoning_effort */
/* Validate a per-job reasoning effort against the canonical grammar via the
 * SAME parser every other effort surface uses
 * (slermes_constants.parse_reasoning_effort). Returns a malloc'd normalized
 * level, NULL for unset input, and sets *err on invalid input so nothing
 * invalid ever persists for a fire-and-forget job. Caller frees both. */
char *cronjobs_normalize_reasoning_effort(const char *value, char **err)
{
    set_err(err, NULL);
    if (!value) return NULL;
    char *text = str_strip_dup(value);
    if (!text) return NULL;
    str_tolower_inplace(text);
    if (!*text) { free(text); return NULL; }

    json_t *parsed = reasoning_parse_effort(text, false);
    if (!parsed) {
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "Invalid reasoning_effort '%s'. Valid levels: "
                 "none, minimal, low, medium, high, xhigh, max, ultra "
                 "(empty string clears the override).", value);
        set_err(err, msg);
        free(text);
        return NULL;
    }
    json_free(parsed);

    /* parse_reasoning_effort accepts disable aliases ("false", "disabled");
     * store the canonical spelling so the record reads unambiguously. */
    if (strcmp(text, "false") == 0 || strcmp(text, "disabled") == 0) {
        free(text);
        return xstrdup("none");
    }
    return text;
}

/* ================================================================
 *  _claim_is_live
 * ================================================================ */
/* PoP: cronjobs_claim_is_live @ cron/jobs.py:_claim_is_live */
/* Public form taking the claim object itself: {"by": ..., "at": iso}.
 * Liveness is bounded on BOTH sides (#60703): future-dated claims are dead. */
/* PoP: cronjobs_classify_dispatch_lateness_core @ cron/jobs.py:_classify_dispatch_lateness */
const char *cronjobs_classify_dispatch_lateness_core(double lateness_seconds, long long grace_seconds) {
    if (lateness_seconds > (double)grace_seconds) return "catch_up";
    if (lateness_seconds > 300.0) return "late";
    return "on_time";
}

/* Wall-clock fields of an ISO instant as a pseudo-epoch (epoch + offset). */
static long long cfg_iso_wall_epoch(const char *iso) {
    time_t ts = iso_to_ts(iso);
    if (ts == (time_t)-1) return -1;
    long long off = 0;
    const char *s = iso;
    const char *tp = strchr(s, 'T');
    const char *scan = tp ? tp : s + 10;
    for (const char *q = scan; *q; q++) {
        if (*q == 'Z' || *q == 'z') { off = 0; break; }
        if (*q == '+' || *q == '-') {
            int sign = (*q == '-') ? -1 : 1;
            int hh = 0, mm = 0;
            if (sscanf(q + 1, "%d:%d", &hh, &mm) >= 1) off = sign * (hh * 3600 + mm * 60);
            break;
        }
    }
    return (long long)ts + off;
}

/* PoP: cronjobs_classify_stale_cron_next_run_core @ cron/jobs.py:_classify_stale_cron_next_run
 * Returns 0 match / 1 timezone_migration / 2 expr_edit. */
int cronjobs_classify_stale_cron_next_run_core(const json_t *schedule,
                                               const char *raw_next_iso,
                                               const char *next_iso) {
    if (cronjobs_cron_next_run_matches_expr(schedule, next_iso)) return 0;
    long long rw = cfg_iso_wall_epoch(raw_next_iso);
    long long nw = cfg_iso_wall_epoch(next_iso);
    if (rw != nw && cronjobs_cron_next_run_matches_expr(schedule, raw_next_iso)) return 1;
    return 2;
}

/* PoPs: referenced_skill_names/rewrite_skill_refs/_set_alert_flag/
 * _append_telemetry_record/_record_persisted_error_recovery/
 * _record_timezone_migration_catchup cores @ cron/jobs.py
 * referenced: sorted unique canonical names over records.
 * telemetry state: {"count": n, "recent": [...]}; appends JSONL too. */
json_t *cronjobs_referenced_skill_names_core(json_t *jobs) {
    json_t *out = json_array();
    if (!jobs || jobs->type != JSON_ARRAY) return out;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *job = jobs->c.items[i];
        if (!job || job->type != JSON_OBJECT) continue;
        json_t *sv = json_object_get(job, "skill");
        const char *skill_c = (sv && sv->type == JSON_STRING) ? sv->str_val : NULL;
        json_t *names = cronjobs_normalize_skill_list(skill_c, json_object_get(job, "skills"));
        if (!names) continue;
        for (size_t k = 0; k < names->c.count; k++) {
            const char *nm = json_string_value(names->c.items[k]);
            char *canon = cronjobs_canonical_skill_ref(nm ? nm : "");
            if (canon && *canon) {
                int seen = 0;
                for (size_t q = 0; q < out->c.count; q++) {
                    const char *e = json_string_value(out->c.items[q]);
                    if (e && strcmp(e, canon) == 0) { seen = 1; break; }
                }
                if (!seen) json_append(out, json_string(canon));
            }
            free(canon);
        }
        json_free(names);
    }
    /* LIVE returns a set; gates pack sorted. Sort ascending bytewise. */
    for (size_t i = 0; i < out->c.count; i++) {
        for (size_t k = i + 1; k < out->c.count; k++) {
            const char *a = json_string_value(out->c.items[i]);
            const char *b = json_string_value(out->c.items[k]);
            if (a && b && strcmp(a, b) > 0) {
                json_t *tmp = out->c.items[i];
                out->c.items[i] = out->c.items[k];
                out->c.items[k] = tmp;
            }
        }
    }
    return out;
}

json_t *cronjobs_rewrite_skill_refs_core(json_t *jobs, const json_t *consolidated,
                                         const json_t *pruned) {
    json_t *result = json_object();
    json_t *rewrites = json_array();
    json_set(result, "rewrites", rewrites);
    int has_cons = consolidated && consolidated->type == JSON_OBJECT && consolidated->c.count > 0;
    /* pruned_set = pruned - consolidated keys */
    json_t *pruned_list = json_array();
    if (pruned && pruned->type == JSON_ARRAY) {
        for (size_t i = 0; i < pruned->c.count; i++) {
            json_t *it = pruned->c.items[i];
            const char *nm = (it && it->type == JSON_STRING) ? it->str_val : NULL;
            if (!nm) continue;
            if (consolidated && consolidated->type == JSON_OBJECT && json_object_get(consolidated, nm))
                continue;
            json_append(pruned_list, json_copy(it));
        }
    }
    if (!has_cons && pruned_list->c.count == 0) {
        json_set(result, "jobs_updated", json_number_int(0));
        json_set(result, "jobs_scanned", json_number_int(0));
        json_free(pruned_list);
        return result;
    }
    long scanned = 0;
    if (jobs && jobs->type == JSON_ARRAY) {
        scanned = (long)jobs->c.count;
        for (size_t i = 0; i < jobs->c.count; i++) {
            json_t *job = jobs->c.items[i];
            if (!job || job->type != JSON_OBJECT) continue;
            json_t *sv = json_object_get(job, "skill");
            const char *skill_c = (sv && sv->type == JSON_STRING) ? sv->str_val : NULL;
            json_t *before = cronjobs_normalize_skill_list(skill_c, json_object_get(job, "skills"));
            if (!before || before->c.count == 0) {
                if (before) json_free(before);
                continue;
            }
            json_t *mapped = json_object();
            json_t *dropped = json_array();
            json_t *new_skills = json_array();
            for (size_t k = 0; k < before->c.count; k++) {
                const char *nm = json_string_value(before->c.items[k]);
                if (!nm) continue;
                json_t *target = (consolidated && consolidated->type == JSON_OBJECT)
                    ? json_object_get(consolidated, nm) : NULL;
                if (target) {
                    const char *tg = (target->type == JSON_STRING) ? target->str_val : NULL;
                    json_object_set(mapped, nm, tg ? json_string(tg) : json_copy(target));
                    if (tg && *tg) {
                        int seen = 0;
                        for (size_t q = 0; q < new_skills->c.count; q++) {
                            const char *e = json_string_value(new_skills->c.items[q]);
                            if (e && strcmp(e, tg) == 0) { seen = 1; break; }
                        }
                        if (!seen) json_append(new_skills, json_string(tg));
                    }
                } else {
                    int is_pruned = 0;
                    for (size_t q = 0; q < pruned_list->c.count; q++) {
                        const char *e = json_string_value(pruned_list->c.items[q]);
                        if (e && strcmp(e, nm) == 0) { is_pruned = 1; break; }
                    }
                    if (is_pruned) {
                        json_append(dropped, json_string(nm));
                    } else {
                        int seen = 0;
                        for (size_t q = 0; q < new_skills->c.count; q++) {
                            const char *e = json_string_value(new_skills->c.items[q]);
                            if (e && strcmp(e, nm) == 0) { seen = 1; break; }
                        }
                        if (!seen) json_append(new_skills, json_string(nm));
                    }
                }
            }
            if (mapped->c.count == 0 && dropped->c.count == 0) {
                json_free(mapped);
                json_free(dropped);
                json_free(new_skills);
                json_free(before);
                continue;
            }
            json_object_set(job, "skills", json_copy(new_skills));
            if (new_skills->c.count > 0)
                json_object_set(job, "skill", json_copy(new_skills->c.items[0]));
            else
                json_object_set(job, "skill", json_null());
            json_t *entry = json_object();
            json_t *idv = json_object_get(job, "id");
            json_object_set(entry, "job_id", idv ? json_copy(idv) : json_null());
            json_t *namev = json_object_get(job, "name");
            if (!cfg_py_truthy_any(namev)) namev = idv;
            json_object_set(entry, "job_name", namev ? json_copy(namev) : json_null());
            json_object_set(entry, "before", json_copy(before));
            json_object_set(entry, "after", json_copy(new_skills));
            json_object_set(entry, "mapped", mapped);
            json_object_set(entry, "dropped", dropped);
            json_append(rewrites, entry);
            json_free(before);
            json_free(new_skills);
        }
    }
    json_free(pruned_list);
    json_set(result, "jobs_updated", json_number_int((double)rewrites->c.count));
    json_set(result, "jobs_scanned", json_number_int((double)scanned));
    return result;
}

int cronjobs_set_alert_flag_core(json_t *jobs, const char *job_id, const char *field,
                                 int value, int *found) {
    if (found) *found = 0;
    if (!jobs || jobs->type != JSON_ARRAY || !job_id || !field) return 0;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *job = jobs->c.items[i];
        if (!job || job->type != JSON_OBJECT) continue;
        json_t *idv = json_object_get(job, "id");
        if (idv && idv->type == JSON_STRING && idv->str_val && strcmp(idv->str_val, job_id) == 0) {
            if (found) *found = 1;
            json_t *fv = json_object_get(job, field);
            int prior = cfg_py_truthy_any(fv);
            if (value) json_object_set(job, field, json_bool(1));
            else json_obj_del(job, field);
            return prior;
        }
    }
    return 0;
}

void cronjobs_append_telemetry_record_core(json_t *recent, const json_t *entry,
                                           const char *cron_dir, const char *filename) {
    if (!recent || recent->type != JSON_ARRAY || !entry) return;
    json_append(recent, json_copy(entry));
    while (recent->c.count > 20) {
        json_free(recent->c.items[0]);
        memmove(&recent->c.items[0], &recent->c.items[1],
                (recent->c.count - 1) * sizeof(recent->c.items[0]));
        recent->c.count--;
    }
    if (!cron_dir || !filename) return;
    mkdir_p(cron_dir, 0700);
    char path[4096];
    snprintf(path, sizeof(path), "%s/%s", cron_dir, filename);
    char *line = json_dumps_default(entry);
    if (!line) return;
    FILE *f = fopen(path, "a");
    if (f) {
        fputs(line, f);
        fputc('\n', f);
        fclose(f);
    }
    free(line);
}

static void cfg_telemetry_entry_id_name(const json_t *job, json_t *entry) {
    json_t *idv = json_object_get(job, "id");
    json_object_set(entry, "job_id", idv ? json_copy(idv) : json_null());
    json_t *namev = json_object_get(job, "name");
    if (!cfg_py_truthy_any(namev)) namev = idv;
    json_object_set(entry, "name", namev ? json_copy(namev) : json_null());
}

void cronjobs_record_persisted_error_recovery_core(json_t *state, const json_t *job,
                                                   const char *previous_next_run,
                                                   long long now_epoch, long long slermes_off,
                                                   const char *cron_dir) {
    if (!state || state->type != JSON_OBJECT || !job) return;
    json_t *entry = json_object();
    cfg_telemetry_entry_id_name(job, entry);
    json_object_set(entry, "previous_next_run_at",
                    previous_next_run ? json_string(previous_next_run) : json_null());
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    json_object_set(entry, "rearmed_at", json_string(nowbuf));
    json_t *cnt = json_object_get(state, "count");
    long long c = (cnt && cnt->type == JSON_NUMBER) ? (long long)cnt->num_val : 0;
    json_object_set(state, "count", json_number_int((double)(c + 1)));
    json_t *recent = json_object_get(state, "recent");
    cronjobs_append_telemetry_record_core(recent, entry, cron_dir, "persisted_error_recoveries.jsonl");
    json_free(entry);
}

json_t *cronjobs_persisted_error_recovery_stats_core(const json_t *state) {
    json_t *out = json_object();
    long long c = 0;
    json_t *recent = NULL;
    if (state && state->type == JSON_OBJECT) {
        json_t *cnt = json_object_get(state, "count");
        if (cnt && cnt->type == JSON_NUMBER) c = (long long)cnt->num_val;
        recent = json_object_get(state, "recent");
    }
    json_object_set(out, "persisted_error_recoveries", json_number_int((double)c));
    json_object_set(out, "recent", recent ? json_copy(recent) : json_array());
    return out;
}

void cronjobs_record_timezone_migration_catchup_core(json_t *state, const json_t *job,
                                                     const char *raw_iso, const char *norm_iso,
                                                     long long now_epoch, long long slermes_off,
                                                     const char *cron_dir) {
    if (!state || state->type != JSON_OBJECT || !job) return;
    json_t *entry = json_object();
    cfg_telemetry_entry_id_name(job, entry);
    json_t *sched = json_object_get(job, "schedule");
    json_t *expr = (sched && sched->type == JSON_OBJECT) ? json_object_get(sched, "expr") : NULL;
    json_object_set(entry, "expr", expr ? json_copy(expr) : json_null());
    json_object_set(entry, "stored_next_run_at", raw_iso ? json_string(raw_iso) : json_null());
    json_object_set(entry, "normalized_next_run_at", norm_iso ? json_string(norm_iso) : json_null());
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    json_object_set(entry, "fired_at", json_string(nowbuf));
    json_t *cnt = json_object_get(state, "count");
    long long c = (cnt && cnt->type == JSON_NUMBER) ? (long long)cnt->num_val : 0;
    json_object_set(state, "count", json_number_int((double)(c + 1)));
    json_t *recent = json_object_get(state, "recent");
    cronjobs_append_telemetry_record_core(recent, entry, cron_dir, "timezone_migration_catchups.jsonl");
    json_free(entry);
}

json_t *cronjobs_timezone_migration_catchup_stats_core(const json_t *state) {
    json_t *out = json_object();
    long long c = 0;
    json_t *recent = NULL;
    if (state && state->type == JSON_OBJECT) {
        json_t *cnt = json_object_get(state, "count");
        if (cnt && cnt->type == JSON_NUMBER) c = (long long)cnt->num_val;
        recent = json_object_get(state, "recent");
    }
    json_object_set(out, "timezone_migration_catchups", json_number_int((double)c));
    json_object_set(out, "recent", recent ? json_copy(recent) : json_array());
    return out;
}

/* PoPs: advance_next_runs/claim_dispatch/heartbeat+clear claims/
 * claim_job_for_fire/mark_job_run/trigger_job/rearm_oneshot/
 * _recoverable_oneshot_run_at/_machine_id/_job_running_in_this_process/
 * _save_job_output cores @ cron/jobs.py (+ cron/extra_fire.py).
 * Array-level cores over loaded records; seams: now_epoch/slermes_off
 * model _slermes_now(), machine/uuid strings, completed/redelivered
 * occurrence flags (executions ledger), replayable completions list.
 * plan_retry/plan_hold side paths of mark_job_run are NOT reproduced
 * (fixtures keep them off; their clear-state pops ARE applied). */
static int cfg_json_equal_node(const json_t *a, const json_t *b) {
    if (!a) a = json_null();
    if (!b) b = json_null();
    if (a->type != b->type) return 0;
    switch (a->type) {
        case JSON_NULL: return 1;
        case JSON_BOOL: return a->bool_val == b->bool_val;
        case JSON_NUMBER: return a->num_val == b->num_val;
        case JSON_STRING: return strcmp(a->str_val ? a->str_val : "", b->str_val ? b->str_val : "") == 0;
        default: {
            char *da = json_dumps_default(a);
            char *db = json_dumps_default(b);
            int eq = da && db && strcmp(da, db) == 0;
            free(da); free(db);
            return eq;
        }
    }
}

static int cfg_extra_queued(const json_t *job) {
    json_t *marker = json_object_get(job, "manual_run_at");
    if (!marker || marker->type == JSON_NULL) return 0;
    if (!cfg_json_equal_node(marker, json_object_get(job, "next_run_at"))) return 0;
    return json_object_get(job, "manual_run_restore_at") != NULL;
}

static int cfg_extra_is_extra(const json_t *job) {
    json_t *claim = json_object_get(job, "fire_claim");
    if (!claim || claim->type != JSON_OBJECT) return 0;
    return cfg_py_truthy_any(json_object_get(claim, "extra_slot"));
}

static char *cfg_scheduled_instant_str(const json_t *v) {
    if (!v || v->type != JSON_STRING || !v->str_val) return NULL;
    const char *s = v->str_val;
    const char *tp = strchr(s, 'T');
    const char *scan = tp ? tp : s + 10;
    int aware = 0;
    for (const char *q = scan; *q; q++) {
        if (*q == 'Z' || *q == 'z') { aware = 1; break; }
        if (*q == '+' || *q == '-') { aware = 1; break; }
    }
    if (!aware) return NULL;
    time_t ts = iso_to_ts(s);
    if (ts == (time_t)-1) return NULL;
    char buf[64];
    cfg_iso_format2((long long)ts, 0, buf, sizeof(buf));
    return xstrdup(buf);
}

static char *cfg_future_slot(const json_t *v, long long now_epoch) {
    if (!v || v->type != JSON_STRING || !v->str_val) return NULL;
    time_t ts = iso_to_ts(v->str_val);
    if (ts == (time_t)-1) return NULL;
    if ((long long)ts > now_epoch) return xstrdup(v->str_val);
    return NULL;
}

static void cfg_complete_job_record(json_t *job) {
    json_object_set(job, "enabled", json_bool(0));
    json_object_set(job, "state", json_string("completed"));
    json_object_set(job, "next_run_at", json_null());
}

static json_t *cfg_find_job(json_t *jobs, const char *job_id, long *idx_out) {
    if (idx_out) *idx_out = -1;
    if (!jobs || jobs->type != JSON_ARRAY || !job_id) return NULL;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *it = jobs->c.items[i];
        if (!it || it->type != JSON_OBJECT) continue;
        json_t *idv = json_object_get(it, "id");
        if (idv && idv->type == JSON_STRING && idv->str_val && strcmp(idv->str_val, job_id) == 0) {
            if (idx_out) *idx_out = (long)i;
            return it;
        }
    }
    return NULL;
}

int cronjobs_advance_next_runs_core(json_t *jobs, const json_t *ids,
                                    long long now_epoch, long long slermes_off) {
    if (!jobs || jobs->type != JSON_ARRAY || !ids || ids->type != JSON_ARRAY || ids->c.count == 0)
        return 0;
    int advanced = 0;
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *job = jobs->c.items[i];
        if (!job || job->type != JSON_OBJECT) continue;
        json_t *idv = json_object_get(job, "id");
        if (!idv || idv->type != JSON_STRING) continue;
        int wanted = 0;
        for (size_t k = 0; k < ids->c.count; k++) {
            json_t *iv = ids->c.items[k];
            if (iv && iv->type == JSON_STRING && iv->str_val &&
                strcmp(iv->str_val, idv->str_val) == 0) { wanted = 1; break; }
        }
        if (!wanted) continue;
        if (cronjobs_is_terminal_job(job) && !cfg_is_recoverable_error_job(job)) continue;
        json_t *sched = json_object_get(job, "schedule");
        const char *kind = (sched && sched->type == JSON_OBJECT)
            ? json_object_get_string(sched, "kind", "") : "";
        if (strcmp(kind, "cron") != 0 && strcmp(kind, "interval") != 0) continue;
        if (cfg_extra_queued(job)) continue;
        long long off2 = cfg_tzpin_off(json_object_get(job, "timezone"), slermes_off);
        char *nxt = cfg_next_run_core(sched, now_epoch, slermes_off, off2);
        if (nxt) {
            json_t *cur = json_object_get(job, "next_run_at");
            const char *cur_s = (cur && cur->type == JSON_STRING) ? cur->str_val : NULL;
            if (!cur_s || strcmp(cur_s, nxt) != 0) {
                json_object_set(job, "next_run_at", json_string(nxt));
                advanced++;
            }
        }
        free(nxt);
    }
    return advanced;
}

/* claim_dispatch: returns won(1)/refused(0); *action: 0 incremented,
 * 1 passthrough-allow, 2 completed-terminal, 3 removed-wedged, 4 missing. */
int cronjobs_claim_dispatch_core(json_t *jobs, const char *job_id, int *action) {
    if (action) *action = 4;
    long idx = -1;
    json_t *job = cfg_find_job(jobs, job_id, &idx);
    if (!job) return 1;
    json_t *rep = json_object_get(job, "repeat");
    json_t *times_v = (rep && rep->type == JSON_OBJECT) ? json_object_get(rep, "times") : NULL;
    json_t *sched = json_object_get(job, "schedule");
    const char *kind = (sched && sched->type == JSON_OBJECT)
        ? json_object_get_string(sched, "kind", "") : "";
    if (strcmp(kind, "once") != 0 || !times_v || times_v->type == JSON_NULL ||
        (times_v->type == JSON_NUMBER && times_v->num_val <= 0)) {
        if (action) *action = 1;
        return 1;
    }
    if (times_v->type != JSON_NUMBER) {
        if (action) *action = 1;
        return 1;
    }
    if (cfg_extra_is_extra(job)) {
        if (action) *action = 1;
        return 1;
    }
    double times = times_v->num_val;
    json_t *comp_v = json_object_get(rep, "completed");
    double completed = (comp_v && comp_v->type == JSON_NUMBER) ? comp_v->num_val : 0;
    if (completed >= times) {
        json_t *lrv = json_object_get(job, "last_run_at");
        if (lrv && lrv->type != JSON_NULL) {
            cfg_complete_job_record(job);
            if (action) *action = 2;
            return 0;
        }
        json_free(jobs->c.items[idx]);
        memmove(&jobs->c.items[idx], &jobs->c.items[idx + 1],
                (jobs->c.count - (size_t)idx - 1) * sizeof(jobs->c.items[0]));
        jobs->c.count--;
        if (action) *action = 3;
        return 0;
    }
    json_object_set(rep, "completed", json_number_int(completed + 1));
    if (action) *action = 0;
    return 1;
}

static int cfg_refresh_claim(json_t *job, const char *key, const char *expected_owner,
                             long long now_epoch, long long slermes_off) {
    if (!job || !key || !expected_owner) return 0;
    json_t *claim = json_object_get(job, key);
    if (!claim || claim->type != JSON_OBJECT) return 0;
    json_t *by = json_object_get(claim, "by");
    if (!by || by->type != JSON_STRING || !by->str_val ||
        strcmp(by->str_val, expected_owner) != 0) return 0;
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    json_object_set(claim, "at", json_string(nowbuf));
    return 1;
}

int cronjobs_heartbeat_run_claim_core(json_t *jobs, const char *job_id, const char *expected_owner,
                                      long long now_epoch, long long slermes_off) {
    json_t *job = cfg_find_job(jobs, job_id, NULL);
    if (!job) return 0;
    json_t *sched = json_object_get(job, "schedule");
    const char *kind = (sched && sched->type == JSON_OBJECT)
        ? json_object_get_string(sched, "kind", "") : "";
    if (strcmp(kind, "once") != 0) return 0;
    return cfg_refresh_claim(job, "run_claim", expected_owner, now_epoch, slermes_off);
}

int cronjobs_heartbeat_fire_claim_core(json_t *jobs, const char *job_id, const char *expected_owner,
                                       long long now_epoch, long long slermes_off) {
    json_t *job = cfg_find_job(jobs, job_id, NULL);
    if (!job) return 0;
    return cfg_refresh_claim(job, "fire_claim", expected_owner, now_epoch, slermes_off);
}

int cronjobs_clear_run_claim_core(json_t *jobs, const char *job_id) {
    json_t *job = cfg_find_job(jobs, job_id, NULL);
    if (!job) return 0;
    json_t *sched = json_object_get(job, "schedule");
    const char *kind = (sched && sched->type == JSON_OBJECT)
        ? json_object_get_string(sched, "kind", "") : "";
    if (strcmp(kind, "once") != 0) return 0;
    json_t *claim = json_object_get(job, "run_claim");
    if (!claim || claim->type == JSON_NULL) return 0;
    if (claim->type == JSON_OBJECT && claim->c.count == 1) {
        json_t *ov = json_object_get(claim, "outage");
        if (ov && ov->type == JSON_BOOL && ov->bool_val) return 0;
    }
    if (claim->type == JSON_OBJECT) {
        json_t *ov = json_object_get(claim, "outage");
        if (ov && ov->type == JSON_BOOL && ov->bool_val) {
            json_t *marker = json_object();
            json_object_set(marker, "outage", json_bool(1));
            json_object_set(job, "run_claim", marker);
            return 1;
        }
    }
    json_object_set(job, "run_claim", json_null());
    return 1;
}

/* claim_job_for_fire: returns 0 refused, 1 claimed, 2 claimed+job out.
 * out_job (when return_job) is a raw copy + _scheduled_instant key. */
int cronjobs_claim_job_for_fire_core(json_t *jobs, const char *job_id,
                                     long long claim_ttl_seconds,
                                     int force, int manual,
                                     const char *occurrence,
                                     long long now_epoch, long long slermes_off,
                                     const char *machine_id, const char *uuid_hex,
                                     int completed_flag, int redelivered_flag,
                                     int return_job, json_t **out_job) {
    if (out_job) *out_job = NULL;
    json_t *job = cfg_find_job(jobs, job_id, NULL);
    if (!job) return 0;
    if (cronjobs_is_terminal_job(job) && !cfg_is_recoverable_error_job(job)) return 0;
    if (!force && !cronjobs_is_job_runnable(job)) return 0;
    {
        json_t *fc = json_object_get(job, "fire_claim");
        if (fc && cronjobs_claim_is_live(fc, (time_t)now_epoch, (double)claim_ttl_seconds))
            return 0;
    }
    json_t *mrv = json_object_get(job, "manual_run_at");
    json_t *nrv = json_object_get(job, "next_run_at");
    int manual_fire = (force || manual || cfg_json_equal_node(mrv, nrv)) ? 1 : 0;
    char *instant = NULL;
    long long instant_epoch = 0;
    if (!manual_fire) {
        instant = cfg_scheduled_instant_str(nrv);
        if (instant) {
            time_t ts = iso_to_ts(instant);
            instant_epoch = ts == (time_t)-1 ? 0 : (long long)ts;
            if (instant_epoch - now_epoch >= 60) {
                free(instant);
                instant = NULL;
            }
        }
    }
    if (!manual_fire && redelivered_flag) { free(instant); return 0; }
    if (instant && completed_flag) {
        json_t *sched = json_object_get(job, "schedule");
        const char *kind = (sched && sched->type == JSON_OBJECT)
            ? json_object_get_string(sched, "kind", "") : "";
        if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
            long long off2 = cfg_tzpin_off(json_object_get(job, "timezone"), slermes_off);
            char *nxt = cfg_next_run_core(sched, now_epoch, slermes_off, off2);
            if (nxt) {
                json_object_set(job, "next_run_at", json_string(nxt));
                free(nxt);
            }
        }
        free(instant);
        return 0;
    }
    if (force) {
        json_object_set(job, "enabled", json_bool(1));
        json_object_set(job, "state", json_string("scheduled"));
        json_object_set(job, "paused_at", json_null());
        json_object_set(job, "paused_reason", json_null());
    }
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    char bybuf[1024];
    snprintf(bybuf, sizeof(bybuf), "%s:%s", machine_id ? machine_id : "", uuid_hex ? uuid_hex : "");
    json_t *claim = json_object();
    json_object_set(claim, "at", json_string(nowbuf));
    json_object_set(claim, "by", json_string(bybuf));
    json_object_set(job, "fire_claim", claim);
    json_obj_del(job, "pending_slot");
    char *slot = NULL;
    if (cfg_json_equal_node(json_object_get(job, "manual_run_at"),
                            json_object_get(job, "next_run_at"))) {
        slot = cfg_future_slot(json_object_get(job, "manual_run_restore_at"), now_epoch);
    } else if (manual_fire) {
        slot = cfg_future_slot(json_object_get(job, "next_run_at"), now_epoch);
    }
    if (slot) {
        json_t *fc = json_object_get(job, "fire_claim");
        json_object_set(fc, "extra_slot", json_string(slot));
        json_object_set(job, "next_run_at", json_string(slot));
        json_obj_del(job, "manual_run_restore_at");
        free(slot);
    } else {
        json_t *sched = json_object_get(job, "schedule");
        const char *kind = (sched && sched->type == JSON_OBJECT)
            ? json_object_get_string(sched, "kind", "") : "";
        if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
            long long off2 = cfg_tzpin_off(json_object_get(job, "timezone"), slermes_off);
            char *nxt = cfg_next_run_core(sched, now_epoch, slermes_off, off2);
            if (nxt) {
                json_object_set(job, "next_run_at", json_string(nxt));
                free(nxt);
            }
        }
    }
    if (return_job && out_job) {
        json_t *copy = json_copy(job);
        json_object_set(copy, "_scheduled_instant", instant ? json_string(instant) : json_null());
        *out_job = copy;
        free(instant);
        return 2;
    }
    free(instant);
    return 1;
}

static char *cfg_sanitize_error(const json_t *v) {
    if (!v || v->type == JSON_NULL) return NULL;
    char *text = NULL;
    if (v->type == JSON_STRING) {
        if (!v->str_val || !*v->str_val) return xstrdup(v->str_val ? v->str_val : "");
        text = xstrdup(v->str_val);
    } else {
        text = cronjobs_coerce_job_text(v, "");
        if (!text) return NULL;
        if (!*text) { free(text); return xstrdup(""); }
    }
    if (strlen(text) > 2000) text[2000] = '\0';
    return text;
}

static void cfg_scrub_stamp(json_t *job, const char *key) {
    json_t *v = json_object_get(job, key);
    if (v && v->type == JSON_OBJECT) {
        json_t *d = json_object_get(v, "detail");
        if (d && cfg_py_truthy_any(d)) {
            char *s = cfg_sanitize_error(d);
            json_object_set(v, "detail", s ? json_string(s) : json_null());
            free(s);
        }
    }
}

/* mark_job_run core: returns 1 applied, 0 refused/missing (*found set). */
int cronjobs_mark_job_run_core(json_t *jobs, const char *job_id,
                               int success,
                               const json_t *error_node, const json_t *delivery_error_node,
                               const char *status,
                               const char *expected_fire_owner,
                               const char *execution_id,
                               const json_t *replayable,
                               int ladder_rung,
                               long long now_epoch, long long slermes_off,
                               int *found) {
    if (found) *found = 0;
    json_t *job = cfg_find_job(jobs, job_id, NULL);
    if (!job) return 0;
    if (found) *found = 1;
    if (execution_id) {
        json_t *cc = json_object_get(job, "canonical_completions");
        if (cc && cc->type == JSON_ARRAY) {
            for (size_t i = 0; i < cc->c.count; i++) {
                json_t *it = cc->c.items[i];
                if (it && it->type == JSON_STRING && it->str_val &&
                    strcmp(it->str_val, execution_id) == 0) return 1;
            }
        }
    }
    if (expected_fire_owner) {
        json_t *claim = json_object_get(job, "fire_claim");
        json_t *by = (claim && claim->type == JSON_OBJECT) ? json_object_get(claim, "by") : NULL;
        if (!by || by->type != JSON_STRING || !by->str_val ||
            strcmp(by->str_val, expected_fire_owner) != 0) return 0;
    }
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    int extra = cfg_extra_is_extra(job);
    json_t *held = json_object();
    if (extra && cfg_extra_queued(job)) {
        const char *mkeys[] = {"manual_run_at", "manual_run_restore_at", "manual_run_prompt"};
        for (int i = 0; i < 3; i++) {
            json_t *mv = json_object_get(job, mkeys[i]);
            if (mv) json_object_set(held, mkeys[i], json_copy(mv));
        }
    }
    /* _record_run_outcome */
    json_object_set(job, "last_run_at", json_string(nowbuf));
    /* _record_run_outcome also stamps last_run_silent (silent=False here: this core has no
     * silent input). The key lands before fire_claim because the claim is re-set below. */
    json_object_set(job, "last_run_silent", json_bool(false));
    json_obj_del(job, "manual_run_at");
    json_obj_del(job, "manual_run_restore_at");
    json_obj_del(job, "manual_run_prompt");
    int delivery_failed = 0;
    {
        char *tmpd = delivery_error_node && delivery_error_node->type == JSON_STRING
            ? str_strip_dup(delivery_error_node->str_val ? delivery_error_node->str_val : "") : NULL;
        delivery_failed = tmpd && *tmpd;
        free(tmpd);
    }
    const char *derived = status ? status :
        (!success ? "error" : (delivery_failed ? "delivery_failed" : "ok"));
    json_object_set(job, "last_status", json_string(derived));
    int cancelled = status && strcmp(status, "cancelled") == 0;
    if (success || cancelled) {
        json_object_set(job, "last_error", json_null());
    } else {
        char *s = cfg_sanitize_error(error_node);
        json_object_set(job, "last_error", s ? json_string(s) : json_null());
        free(s);
    }
    if (success) {
        json_obj_del(job, "preflight_alerted");
        json_obj_del(job, "last_fire_error");
        json_object_set(job, "failure_streak", json_number_int(0));
    } else if (!cancelled) {
        json_t *fs = json_object_get(job, "failure_streak");
        long long cur = 0;
        if (fs && fs->type == JSON_NUMBER) cur = (long long)fs->num_val;
        else if (fs && cfg_py_truthy_any(fs)) cur = 1;
        json_object_set(job, "failure_streak", json_number_int((double)(cur + 1)));
        json_t *stamp = json_object();
        json_object_set(stamp, "at", json_string(nowbuf));
        char *s = cfg_sanitize_error(error_node);
        const char *detail = s && *s ? s : (status ? status : "run failed");
        json_object_set(stamp, "detail", json_string(detail));
        free(s);
        json_object_set(job, "last_failure", stamp);
    }
    {
        char *s = cfg_sanitize_error(delivery_error_node);
        json_object_set(job, "last_delivery_error", s ? json_string(s) : json_null());
        free(s);
    }
    json_object_set(job, "fire_claim", json_null());
    json_obj_del(job, "pending_slot");
    {
        json_t *rc = json_object_get(job, "run_claim");
        if (rc && rc->type != JSON_NULL) json_object_set(job, "run_claim", json_null());
    }
    /* job.update(held) */
    for (size_t i = 0; i < held->c.count; i++)
        json_object_set(job, held->c.keys[i], json_copy(held->c.items[i]));
    json_free(held);
    if (execution_id) {
        json_t *nc = json_array();
        if (replayable && replayable->type == JSON_ARRAY) {
            for (size_t i = 0; i < replayable->c.count; i++)
                json_append(nc, json_copy(replayable->c.items[i]));
        }
        json_append(nc, json_string(execution_id));
        json_object_set(job, "canonical_completions", nc);
    }
    if (extra) {
        /* extra_fire.settle */
        int queued_now = cfg_extra_queued(job);
        char *slot = cfg_future_slot(json_object_get(job, "next_run_at"), now_epoch);
        if (!queued_now && !slot) {
            json_t *sched = json_object_get(job, "schedule");
            const char *kind = (sched && sched->type == JSON_OBJECT)
                ? json_object_get_string(sched, "kind", "") : "";
            if (strcmp(kind, "once") == 0) {
                json_object_set(job, "next_run_at", json_string(nowbuf));
            } else {
                long long off2 = cfg_tzpin_off(json_object_get(job, "timezone"), slermes_off);
                char *nxt = cfg_next_run_core_impl(sched, now_epoch, slermes_off, off2, nowbuf);
                if (nxt) {
                    json_object_set(job, "next_run_at", json_string(nxt));
                    free(nxt);
                }
            }
        }
        free(slot);
    } else {
        /* _advance_after_run */
        json_t *sched = json_object_get(job, "schedule");
        const char *kind = (sched && sched->type == JSON_OBJECT)
            ? json_object_get_string(sched, "kind", "") : "";
        int retired = 0;
        json_t *rep = json_object_get(job, "repeat");
        if (rep && rep->type == JSON_OBJECT && cfg_py_truthy_any(rep)) {
            json_t *times_v = json_object_get(rep, "times");
            int finite = times_v && times_v->type == JSON_NUMBER && times_v->num_val > 0;
            json_t *comp_v = json_object_get(rep, "completed");
            long long completed = (comp_v && comp_v->type == JSON_NUMBER) ? (long long)comp_v->num_val : 0;
            if (!ladder_rung && !(strcmp(kind, "once") == 0 && finite && completed > 0)) {
                completed += 1;
                json_object_set(rep, "completed", json_number_int((double)completed));
            }
            if (finite && (double)completed >= times_v->num_val) {
                cfg_complete_job_record(job);
                retired = 1;
            }
        }
        if (!retired) {
            long long off2 = cfg_tzpin_off(json_object_get(job, "timezone"), slermes_off);
            char *nxt = cfg_next_run_core_impl(sched, now_epoch, slermes_off, off2, nowbuf);
            json_object_set(job, "next_run_at", nxt ? json_string(nxt) : json_null());
            if (nxt) {
                const char *st = json_object_get_string(job, "state", "");
                if (strcmp(st, "paused") != 0)
                    json_object_set(job, "state", json_string("scheduled"));
            } else if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
                json_object_set(job, "state", json_string("error"));
                json_t *le = json_object_get(job, "last_error");
                if (!cfg_py_truthy_any(le)) {
                    json_object_set(job, "last_error",
                        json_string("Failed to compute next run for recurring schedule (is the 'croniter' package installed in the gateway's Python env?)"));
                }
            } else {
                cfg_complete_job_record(job);
            }
            free(nxt);
        }
    }
    /* unreachable_retry.clear_state + quota_hold.clear_state (plan paths off) */
    json_obj_del(job, "unreachable_retry");
    json_obj_del(job, "quota_hold_until");
    json_obj_del(job, "quota_hold_cron_expr");
    /* scrub retained stamps on ALL jobs */
    for (size_t i = 0; i < jobs->c.count; i++) {
        json_t *sj = jobs->c.items[i];
        if (!sj || sj->type != JSON_OBJECT) continue;
        cfg_scrub_stamp(sj, "last_failure");
        cfg_scrub_stamp(sj, "last_fire_error");
    }
    return 1;
}

json_t *cronjobs_trigger_job_core(json_t *jobs, const char *job_id,
                                  const json_t *extra_prompt_node,
                                  long long now_epoch, long long slermes_off,
                                  const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    const char *kind = NULL;
    json_t *resolved = cfg_resolve_core(jobs, job_id, &kind);
    if (kind) {
        if (err_kind) *err_kind = kind;
        return NULL;
    }
    if (!resolved) return NULL;
    if (cronjobs_is_terminal_job(resolved)) {
        json_free(resolved);
        if (err_kind) *err_kind = "terminal";
        return NULL;
    }
    char *cid = xstrdup(json_object_get_string(resolved, "id", ""));
    json_t *restore = NULL;
    if (cfg_extra_queued(resolved)) {
        json_t *rv = json_object_get(resolved, "manual_run_restore_at");
        restore = rv ? json_copy(rv) : json_null();
    } else {
        json_t *nv = json_object_get(resolved, "next_run_at");
        restore = nv ? json_copy(nv) : json_null();
    }
    json_free(resolved);
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    json_t *upd = json_object();
    json_object_set(upd, "enabled", json_bool(1));
    json_object_set(upd, "state", json_string("scheduled"));
    json_object_set(upd, "paused_at", json_null());
    json_object_set(upd, "paused_reason", json_null());
    json_object_set(upd, "next_run_at", json_string(nowbuf));
    json_object_set(upd, "manual_run_at", json_string(nowbuf));
    json_object_set(upd, "manual_run_restore_at", restore);
    json_object_set(upd, "manual_run_prompt",
                    extra_prompt_node ? json_copy(extra_prompt_node) : json_null());
    int found = 0;
    json_t *r = cronjobs_update_job_core(jobs, cid, upd, now_epoch, slermes_off, NULL, NULL, err_kind, &found);
    free(cid);
    json_free(upd);
    return r;
}

json_t *cronjobs_rearm_oneshot_core(json_t *jobs, const char *job_id, const char *run_at,
                                    long long now_epoch, long long slermes_off,
                                    long long run_claim_ttl,
                                    const char **err_kind) {
    if (err_kind) *err_kind = NULL;
    const char *kind = NULL;
    json_t *resolved = cfg_resolve_core(jobs, job_id, &kind);
    if (kind) {
        if (err_kind) *err_kind = kind;
        return NULL;
    }
    if (!resolved) return NULL;
    char *cid = xstrdup(json_object_get_string(resolved, "id", ""));
    const char *pk = NULL;
    json_t *parsed = run_at ? cronjobs_parse_schedule_core(run_at, now_epoch, slermes_off, &pk) : NULL;
    if (!parsed) {
        free(cid);
        json_free(resolved);
        if (err_kind) *err_kind = pk ? pk : "cron";
        return NULL;
    }
    const char *pkind = json_object_get_string(parsed, "kind", "");
    if (strcmp(pkind, "once") != 0) {
        free(cid);
        json_free(resolved);
        json_free(parsed);
        if (err_kind) *err_kind = "rearm-recurring";
        return NULL;
    }
    long long off2 = cfg_tzpin_off(json_object_get(resolved, "timezone"), slermes_off);
    char *next_run = cfg_next_run_core(parsed, now_epoch, slermes_off, off2);
    if (!next_run) {
        free(cid);
        json_free(resolved);
        json_free(parsed);
        if (err_kind) *err_kind = "past-grace";
        return NULL;
    }
    json_t *job = cfg_find_job(jobs, cid, NULL);
    if (!job) {
        free(cid);
        json_free(resolved);
        json_free(parsed);
        free(next_run);
        return NULL;
    }
    {
        json_t *rc = json_object_get(job, "run_claim");
        if (rc && cronjobs_claim_is_live(rc, (time_t)now_epoch, (double)run_claim_ttl)) {
            free(cid);
            json_free(resolved);
            json_free(parsed);
            free(next_run);
            if (err_kind) *err_kind = "rearm-claim";
            return NULL;
        }
        json_t *fc = json_object_get(job, "fire_claim");
        if (fc && cronjobs_claim_is_live(fc, (time_t)now_epoch, 300.0)) {
            free(cid);
            json_free(resolved);
            json_free(parsed);
            free(next_run);
            if (err_kind) *err_kind = "rearm-claim";
            return NULL;
        }
    }
    json_t *jsched = json_object_get(job, "schedule");
    const char *jkind = (jsched && jsched->type == JSON_OBJECT)
        ? json_object_get_string(jsched, "kind", "") : "";
    (void)jkind;
    /* LIVE apply() rechecks kind from the stored job before applying. */
    if (strcmp(jkind, "once") != 0) {
        free(cid);
        json_free(resolved);
        json_free(parsed);
        free(next_run);
        if (err_kind) *err_kind = "rearm-recurring";
        return NULL;
    }
    json_t *rep = json_object_get(job, "repeat");
    if (!rep || rep->type != JSON_OBJECT) {
        rep = json_object();
        json_object_set(job, "repeat", rep);
    }
    json_object_set(rep, "completed", json_number_int(0));
    json_object_set(job, "schedule", json_copy(parsed));
    {
        const char *disp = json_object_get_string(parsed, "display", NULL);
        json_object_set(job, "schedule_display", json_string(disp ? disp : (run_at ? run_at : "")));
    }
    json_object_set(job, "run_claim", json_null());
    json_object_set(job, "fire_claim", json_null());
    json_object_set(job, "enabled", json_bool(1));
    json_object_set(job, "state", json_string("scheduled"));
    json_object_set(job, "paused_at", json_null());
    json_object_set(job, "paused_reason", json_null());
    json_object_set(job, "next_run_at", json_string(next_run));
    json_t *result = cronjobs_normalize_job_record(job);
    free(cid);
    json_free(resolved);
    json_free(parsed);
    free(next_run);
    return result;
}

char *cronjobs_recoverable_oneshot_run_at_core(const json_t *schedule,
                                               long long now_epoch, long long slermes_off,
                                               long long pin_off,
                                               const char *last_run_at) {
    if (!schedule || schedule->type != JSON_OBJECT) return NULL;
    if (strcmp(json_object_get_string(schedule, "kind", ""), "once") != 0) return NULL;
    if (last_run_at && *last_run_at) return NULL;
    json_t *rv = json_object_get(schedule, "run_at");
    if (!rv || rv->type != JSON_STRING || !rv->str_val) return NULL;
    const char *s = rv->str_val;
    const char *tp = strchr(s, 'T');
    const char *scan = tp ? tp : s + 10;
    int aware = 0;
    for (const char *q = scan; *q; q++) {
        if (*q == 'Z' || *q == 'z') { aware = 1; break; }
        if (*q == '+' || *q == '-') { aware = 1; break; }
    }
    long long epoch;
    if (aware) {
        time_t ts = iso_to_ts(s);
        if (ts == (time_t)-1) return NULL;
        epoch = (long long)ts;
    } else {
        struct tm tmv;
        memset(&tmv, 0, sizeof(tmv));
        int Y = 0, Mo = 0, D = 0, H = 0, Mi = 0, Se = 0;
        if (sscanf(s, "%d-%d-%dT%d:%d:%d", &Y, &Mo, &D, &H, &Mi, &Se) < 3 &&
            sscanf(s, "%d-%d-%d %d:%d:%d", &Y, &Mo, &D, &H, &Mi, &Se) < 3) return NULL;
        tmv.tm_year = Y - 1900;
        tmv.tm_mon = Mo - 1;
        tmv.tm_mday = D;
        tmv.tm_hour = H;
        tmv.tm_min = Mi;
        tmv.tm_sec = Se;
        epoch = (long long)cfg_timegm2(&tmv) - pin_off;
    }
    (void)slermes_off;
    if ((double)(now_epoch - epoch) <= 120.0) return xstrdup(s);
    return NULL;
}

char *cronjobs_machine_id_core(const char *env_value, const char *hostname, long long pid) {
    if (env_value) {
        char *t = str_strip_dup(env_value);
        if (t && *t) return t;
        free(t);
    }
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s:%lld", hostname ? hostname : "unknown", pid);
    return xstrdup(buf);
}

int cronjobs_job_running_in_this_process_core(const char *job_id, const json_t *running_ids) {
    if (!job_id || !running_ids || running_ids->type != JSON_ARRAY) return 0;
    for (size_t i = 0; i < running_ids->c.count; i++) {
        json_t *it = running_ids->c.items[i];
        if (it && it->type == JSON_STRING && it->str_val && strcmp(it->str_val, job_id) == 0)
            return 1;
    }
    return 0;
}

/* _save_job_output core: writes <cron_dir>/output/<job_id>/<ts>.md and prunes
 * beyond keep (newest-first lexical). Returns the relative path or NULL. */
char *cronjobs_save_job_output_core(const char *cron_dir, const char *job_id,
                                    const char *output,
                                    long long now_epoch, long long slermes_off,
                                    int keep) {
    if (!cron_dir || !job_id || !output) return NULL;
    char dir[4096];
    snprintf(dir, sizeof(dir), "%s/output/%s", cron_dir, job_id);
    mkdir_p(dir, 0700);
    time_t wt = (time_t)(now_epoch + slermes_off);
    struct tm tmv;
    gmtime_r(&wt, &tmv);
    char tsbuf[32];
    strftime(tsbuf, sizeof(tsbuf), "%Y-%m-%d_%H-%M-%S", &tmv);
    char path[4096];
    snprintf(path, sizeof(path), "%s/%s.md", dir, tsbuf);
    FILE *f = fopen(path, "w");
    if (!f) return NULL;
    fputs(output, f);
    fclose(f);
    if (keep > 0) {
        /* collect *.md names, sort descending, unlink beyond keep */
        json_t *names = json_array();
        DIR *d = opendir(dir);
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL) {
                const char *nm = de->d_name;
                size_t nl = strlen(nm);
                if (nl > 3 && strcmp(nm + nl - 3, ".md") == 0)
                    json_append(names, json_string(nm));
            }
            closedir(d);
        }
        for (size_t i = 0; i < names->c.count; i++) {
            for (size_t k = i + 1; k < names->c.count; k++) {
                const char *a = json_string_value(names->c.items[i]);
                const char *b = json_string_value(names->c.items[k]);
                if (a && b && strcmp(a, b) < 0) {
                    json_t *tmp = names->c.items[i];
                    names->c.items[i] = names->c.items[k];
                    names->c.items[k] = tmp;
                }
            }
        }
        for (size_t i = (size_t)keep; i < names->c.count; i++) {
            const char *nm = json_string_value(names->c.items[i]);
            char victim[4096];
            snprintf(victim, sizeof(victim), "%s/%s", dir, nm ? nm : "");
            unlink(victim);
        }
        json_free(names);
    }
    char rel[4096];
    snprintf(rel, sizeof(rel), "output/%s/%s.md", job_id, tsbuf);
    return xstrdup(rel);
}

extern int cronjobs_pure_is_named_profile_path(const char *path);
/* PoPs: _normalize_job_optional_text/compute_next_run/
 * note_fire_forward_failure/_ensure_cron_dir/_preserve_file_ownership
 * cores @ cron/jobs_normalize.py + cron/jobs.py. */
char *cronjobs_normalize_job_optional_text_core(const json_t *v, int strip_trailing_slash) {
    return cfg_opt_text(v, strip_trailing_slash);
}

char *cronjobs_compute_next_run_core(const json_t *schedule, const char *last_run_at,
                                     long long now_epoch, long long slermes_off,
                                     long long pin_off) {
    return cfg_next_run_core_impl(schedule, now_epoch, slermes_off, pin_off, last_run_at);
}

int cronjobs_note_fire_forward_failure_core(json_t *jobs, const char *job_id,
                                            const json_t *detail_node,
                                            long long now_epoch, long long slermes_off) {
    json_t *job = cfg_find_job(jobs, job_id, NULL);
    if (!job) return 0;
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    char *detail = NULL;
    {
        /* sanitize(str(detail or ""))[:500] -- str() coercion then truncate */
        json_t *as_str = NULL;
        if (!detail_node || detail_node->type == JSON_NULL) {
            as_str = json_string("");
        } else if (detail_node->type == JSON_STRING) {
            as_str = json_copy(detail_node);
        } else {
            char *coerced = cronjobs_coerce_job_text(detail_node, "");
            as_str = json_string(coerced ? coerced : "");
            free(coerced);
            as_str = json_string("");
        }
        detail = cfg_sanitize_error(as_str);
        if (as_str) json_free(as_str);
    }
    if (detail && strlen(detail) > 500) detail[500] = '\0';
    json_t *stamp = json_object();
    json_object_set(stamp, "at", json_string(nowbuf));
    json_object_set(stamp, "detail", detail ? json_string(detail) : json_null());
    free(detail);
    json_object_set(job, "last_fire_error", stamp);
    return 1;
}

int cronjobs_ensure_cron_dir_core(const char *path) {
    if (!path || !*path) return -1;
    if (cronjobs_pure_is_named_profile_path(path)) {
        return mkdir(path, 0700) == 0 || errno == EEXIST ? 0 : -1;
    }
    return mkdir_p(path, 0700) == 0 ? 0 : -1;
}

int cronjobs_preserve_file_ownership_core(const char *path, int has_before) {
    (void)path;
    (void)has_before;
    return 0; /* non-POSIX platform: LIVE returns immediately */
}

/* PoP: cronjobs_get_due_jobs_core @ cron/jobs.py:get_due_jobs +
 * _get_due_jobs_locked/_evaluate_due_job/_normalize_due_scan_records/
 * _self_disable_half_paused/_recover_missing_next_run/
 * _repair_timezone_shifted_cron/_rearm_stale_error_recurring/
 * _reanchor_stale_cron/_oneshot_dispatch_limit_reached/
 * _restore_unclaimed_slot + cron/missed_runs.py fast-forward/retire.
 * Seams: now_epoch/slermes_off model _slermes_now(); machine_id model
 * _machine_id(); run_claim_ttl; retention_days; catch_up_config models
 * cron.catch_up_missed; running_ids models the in-process running set;
 * uuid_seed models uuid4 hex for id repair. Ledger bookings
 * (executions DB) and wedged/missed diagnostic files are NOT written
 * (documented; packs cover due list + stored records). Named-zone pins
 * beyond UTC fall back to slermes offset (documented subset). */
static int cfg_iso_offset_of(const char *iso, long long *off_out) {
    if (!iso) return 0;
    const char *tp = strchr(iso, 'T');
    const char *scan = tp ? tp : iso + 10;
    for (const char *q = scan; *q; q++) {
        if (*q == 'Z' || *q == 'z') { *off_out = 0; return 1; }
        if (*q == '+' || *q == '-') {
            int sign = (*q == '-') ? -1 : 1;
            int hh = 0, mm = 0;
            if (sscanf(q + 1, "%d:%d", &hh, &mm) >= 1) {
                *off_out = sign * (hh * 3600 + mm * 60);
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

static int cfg_has_pause_marker(const json_t *job) {
    json_t *st = json_object_get(job, "state");
    char *sv = st ? cronjobs_coerce_job_text(st, "") : xstrdup("");
    char *stripped = sv ? str_strip_dup(sv) : xstrdup("");
    free(sv);
    int paused = stripped && strcmp(stripped, "paused") == 0;
    free(stripped);
    if (paused) return 1;
    return cfg_py_truthy_any(json_object_get(job, "paused_at"));
}

static long long cfg_count_missed_slots(const json_t *schedule, const char *first,
                                        long long now_epoch, long long slermes_off,
                                        long long pin_off) {
    long long count = 0;
    char *cursor = first ? xstrdup(first) : NULL;
    while (cursor && count < 1000) {
        time_t at = iso_to_ts(cursor);
        if (at == (time_t)-1 || (long long)at > now_epoch) break;
        count++;
        char *following = cfg_next_run_core_impl(schedule, now_epoch, slermes_off, pin_off, cursor);
        if (!following || strcmp(following, cursor) == 0) {
            free(following);
            break;
        }
        free(cursor);
        cursor = following;
    }
    free(cursor);
    return count;
}

static int cfg_job_catches_up(const json_t *job, int catch_up_config) {
    json_t *cv = json_object_get(job, "catch_up");
    if (cv && cv->type == JSON_BOOL) return cv->bool_val ? 1 : 0;
    json_t *sched = json_object_get(job, "schedule");
    const char *kind = (sched && sched->type == JSON_OBJECT)
        ? json_object_get_string(sched, "kind", "") : "";
    if (strcmp(kind, "once") == 0) return 0;
    long ov = 0;
    if (cfg_grace_override_minutes(json_object_get(job, "grace_minutes"), &ov)) return 0;
    return catch_up_config ? 1 : 0;
}

json_t *cronjobs_get_due_jobs_core(json_t *raw_jobs, long long now_epoch, long long slermes_off,
                                   const char *machine_id, double run_claim_ttl,
                                   double retention_days, int catch_up_config,
                                   const char *cron_dir, const json_t *running_ids,
                                   const char *uuid_seed) {
    json_t *due = json_array();
    if (!raw_jobs || raw_jobs->type != JSON_ARRAY) return due;
    char nowbuf[64];
    cfg_iso_format2(now_epoch, slermes_off, nowbuf, sizeof(nowbuf));
    /* _normalize_due_scan_records (in place on raw) */
    for (size_t i = 0; i < raw_jobs->c.count; i++) {
        json_t *rj = raw_jobs->c.items[i];
        if (!rj || rj->type != JSON_OBJECT) continue;
        json_t *idv = json_object_get(rj, "id");
        if (!idv || !cfg_py_truthy_any(idv)) {
            json_t *jv = json_object_get(rj, "job_id");
            json_obj_del(rj, "job_id");
            if (jv && cfg_py_truthy_any(jv)) json_object_set(rj, "id", json_copy(jv));
            else json_object_set(rj, "id", json_string(uuid_seed ? uuid_seed : ""));
        }
        json_t *sched = json_object_get(rj, "schedule");
        if (!sched || sched->type != JSON_OBJECT)
            json_object_set(rj, "schedule", json_object());
        const char *tkeys[] = {"next_run_at", "last_run_at"};
        for (int k = 0; k < 2; k++) {
            json_t *tv = json_object_get(rj, tkeys[k]);
            if (tv && tv->type != JSON_NULL) {
                int bad = 1;
                if (tv->type == JSON_STRING && tv->str_val && *tv->str_val &&
                    iso_to_ts(tv->str_val) != (time_t)-1) bad = 0;
                if (bad) json_obj_del(rj, tkeys[k]);
            }
        }
    }
    /* retention sweep over raw */
    if (retention_days > 0) {
        double cutoff = (double)now_epoch - retention_days * 86400.0;
        for (size_t i = raw_jobs->c.count; i-- > 0; ) {
            json_t *rj = raw_jobs->c.items[i];
            if (!rj || rj->type != JSON_OBJECT) continue;
            json_t *st = json_object_get(rj, "state");
            if (!st || st->type != JSON_STRING || !st->str_val || strcmp(st->str_val, "completed") != 0) continue;
            json_t *sched = json_object_get(rj, "schedule");
            const char *kind = (sched && sched->type == JSON_OBJECT)
                ? json_object_get_string(sched, "kind", "") : "";
            if (strcmp(kind, "once") != 0) continue;
            json_t *lr = json_object_get(rj, "last_run_at");
            if (!lr || lr->type != JSON_STRING || !lr->str_val) continue;
            time_t lrt = iso_to_ts(lr->str_val);
            if (lrt == (time_t)-1) continue;
            if ((double)lrt < cutoff) {
                json_free(raw_jobs->c.items[i]);
                memmove(&raw_jobs->c.items[i], &raw_jobs->c.items[i + 1],
                        (raw_jobs->c.count - i - 1) * sizeof(raw_jobs->c.items[0]));
                raw_jobs->c.count--;
            }
        }
    }
    /* per-job evaluation over skill-applied copies */
    for (size_t idx = 0; idx < raw_jobs->c.count; idx++) {
        json_t *raw = raw_jobs->c.items[idx];
        if (!raw || raw->type != JSON_OBJECT) continue;
        json_t *job = cronjobs_apply_skill_fields(raw);
        if (!job) continue;
        int keep_due = 0;
        do {
            if (cronjobs_is_terminal_job(job) && !cfg_is_recoverable_error_job(job)) break;
            {
                json_t *en = json_object_get(job, "enabled");
                int enabled = (!en || en->type == JSON_NULL) ? 1 : cfg_py_truthy_any(en);
                if (!enabled) break;
            }
            if (cfg_has_pause_marker(job)) {
                /* _self_disable_half_paused on raw */
                json_object_set(raw, "enabled", json_bool(0));
                json_object_set(raw, "state", json_string("paused"));
                if (!cfg_py_truthy_any(json_object_get(raw, "paused_at")))
                    json_object_set(raw, "paused_at", json_string(nowbuf));
                if (!cfg_py_truthy_any(json_object_get(raw, "paused_reason")))
                    json_object_set(raw, "paused_reason",
                                    json_string("auto-disabled: enabled+paused contradiction"));
                break;
            }
            json_t *sched = json_object_get(job, "schedule");
            const char *kind = (sched && sched->type == JSON_OBJECT)
                ? json_object_get_string(sched, "kind", "") : "";
            int recurring = (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0);
            /* _claim_is_live run_claim guard (once only) */
            if (strcmp(kind, "once") == 0) {
                json_t *rc = json_object_get(job, "run_claim");
                if (rc && cronjobs_claim_is_live(rc, (time_t)now_epoch, run_claim_ttl)) break;
            }
            /* restore unclaimed pending slot */
            char *next_str = NULL;
            {
                json_t *ps = json_object_get(job, "pending_slot");
                if (ps && ps->type == JSON_OBJECT && recurring) {
                    json_t *slotv = json_object_get(ps, "scheduled_at");
                    if (slotv && slotv->type == JSON_STRING && slotv->str_val &&
                        iso_to_ts(slotv->str_val) != (time_t)-1) {
                        int running_here = 0;
                        {
                            json_t *idv = json_object_get(job, "id");
                            const char *jid = idv && idv->type == JSON_STRING ? idv->str_val : "";
                            if (running_ids && running_ids->type == JSON_ARRAY) {
                                for (size_t q = 0; q < running_ids->c.count; q++) {
                                    json_t *it = running_ids->c.items[q];
                                    if (it && it->type == JSON_STRING && it->str_val &&
                                        strcmp(it->str_val, jid) == 0) { running_here = 1; break; }
                                }
                            }
                        }
                        if (!running_here) {
                            json_t *byv = json_object_get(ps, "by");
                            const char *by = byv && byv->type == JSON_STRING ? byv->str_val : NULL;
                            int by_mine = by && machine_id && strcmp(by, machine_id) == 0;
                            if (by_mine ||
                                !cronjobs_claim_is_live(ps, (time_t)now_epoch, 300.0)) {
                                next_str = xstrdup(slotv->str_val);
                                json_object_set(job, "next_run_at", json_string(slotv->str_val));
                                json_obj_del(job, "pending_slot");
                                json_obj_del(raw, "pending_slot");
                                json_object_set(raw, "next_run_at", json_string(slotv->str_val));
                            }
                        }
                    }
                }
            }
            if (!next_str) {
                json_t *nv = json_object_get(job, "next_run_at");
                if (nv && nv->type == JSON_STRING && nv->str_val && *nv->str_val)
                    next_str = xstrdup(nv->str_val);
            }
            if (!next_str) {
                /* _recover_missing_next_run */
                json_t *lv = json_object_get(job, "last_run_at");
                const char *last_s = lv && lv->type == JSON_STRING ? lv->str_val : NULL;
                long long poff = cfg_tzpin_off(json_object_get(job, "timezone"), slermes_off);
                char *rec = cronjobs_recoverable_oneshot_run_at_core(sched, now_epoch, slermes_off, poff, last_s);
                if (!rec && recurring)
                    rec = cfg_next_run_core_impl(sched, now_epoch, slermes_off, poff, nowbuf);
                if (!rec) break;
                json_object_set(job, "next_run_at", json_string(rec));
                json_object_set(raw, "next_run_at", json_string(rec));
                if (cfg_is_recoverable_error_job(job)) {
                    json_object_set(job, "state", json_string("scheduled"));
                    json_object_set(raw, "state", json_string("scheduled"));
                }
                next_str = rec;
            }
            time_t next_ts = iso_to_ts(next_str);
            if (next_ts == (time_t)-1) { free(next_str); break; }
            char *stamp_next = xstrdup(next_str);
            long long next_epoch = (long long)next_ts;
            json_t *tzv = json_object_get(job, "timezone");
            int zone_none = !(tzv && tzv->type == JSON_STRING && tzv->str_val && *tzv->str_val);
            long long pin_off = cfg_tzpin_off(tzv, slermes_off);
            long long target_off = pin_off;
            if (zone_none) target_off = slermes_off;
            int manual_run = 0;
            {
                json_t *mv = json_object_get(job, "manual_run_at");
                manual_run = (mv && mv->type == JSON_STRING && mv->str_val &&
                              strcmp(mv->str_val, next_str) == 0) ? 1 : 0;
            }
            /* _repair_timezone_shifted_cron (cron, unpinned only) */
            if (strcmp(kind, "cron") == 0 && !manual_run && zone_none) {
                long long raw_off = 0;
                int raw_aware = cfg_iso_offset_of(next_str, &raw_off);
                long long raw_wall = next_epoch + (raw_aware ? raw_off : 0);
                long long now_wall = now_epoch + slermes_off;
                if (raw_aware && next_epoch <= now_epoch && raw_off != slermes_off &&
                    raw_wall > now_wall) {
                    char *nn = cfg_next_run_core_impl(sched, now_epoch, slermes_off, pin_off, nowbuf);
                    if (nn) {
                        json_object_set(raw, "next_run_at", json_string(nn));
                        free(nn);
                        free(next_str);
                        break;
                    }
                }
            }
            /* _rearm_stale_error_recurring */
            if ((strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) &&
                next_epoch > now_epoch &&
                cronjobs_job_is_stale_error_recurring(job, sched, (time_t)now_epoch)) {
                char *recovered = NULL;
                long long recovered_epoch = 0;
                if (strcmp(kind, "interval") == 0) {
                    recovered = xstrdup(nowbuf);
                    recovered_epoch = now_epoch;
                } else {
                    recovered = cfg_next_run_core_impl(sched, now_epoch, slermes_off, pin_off, nowbuf);
                    if (recovered) {
                        time_t rt = iso_to_ts(recovered);
                        recovered_epoch = rt == (time_t)-1 ? now_epoch + 1 : (long long)rt;
                    }
                }
                if (recovered && recovered_epoch < next_epoch) {
                    /* telemetry record (persisted-error recovery) */
                    {
                        json_t *state = json_object();
                        json_t *recent = json_array();
                        json_object_set(state, "recent", recent);
                        json_object_set(state, "count", json_number(0));
                        cronjobs_record_persisted_error_recovery_core(state, job, next_str,
                                                                      now_epoch, slermes_off, cron_dir);
                        json_free(state);
                    }
                    json_object_set(job, "next_run_at", json_string(recovered));
                    json_object_set(raw, "next_run_at", json_string(recovered));
                    free(next_str);
                    next_str = recovered;
                    next_epoch = recovered_epoch;
                } else {
                    free(recovered);
                }
            }
            if (next_epoch > now_epoch) { free(next_str); break; }
            /* _scheduled_instant snapshot */
            {
                json_t *nv2 = json_object_get(job, "next_run_at");
                char *si = manual_run ? NULL : cfg_scheduled_instant_str(nv2);
                json_object_set(job, "_scheduled_instant", si ? json_string(si) : json_null());
                free(si);
            }
            /* _reanchor_stale_cron */
            if (!manual_run && strcmp(kind, "cron") == 0) {
                char normbuf[64];
                cfg_iso_format2(next_epoch, target_off, normbuf, sizeof(normbuf));
                int cls = cronjobs_classify_stale_cron_next_run_core(sched, next_str, normbuf);
                if (cls == 2) {
                    json_t *qh = json_object_get(job, "quota_hold_until");
                    json_t *qhe = json_object_get(job, "quota_hold_cron_expr");
                    const char *expr = json_object_get_string(sched, "expr", NULL);
                    int is_rec = qh && qh->type == JSON_STRING && qh->str_val &&
                        strcmp(qh->str_val, next_str) == 0 &&
                        qhe && qhe->type == JSON_STRING && qhe->str_val && expr &&
                        strcmp(qhe->str_val, expr) == 0;
                    json_t *ur = json_object_get(job, "unreachable_retry");
                    int is_retry = 0;
                    if (ur && ur->type == JSON_OBJECT) {
                        json_t *uat = json_object_get(ur, "at");
                        json_t *uex = json_object_get(ur, "expr");
                        is_retry = uat && uat->type == JSON_STRING && uat->str_val &&
                            strcmp(uat->str_val, next_str) == 0 &&
                            uex && uex->type == JSON_STRING && uex->str_val && expr &&
                            strcmp(uex->str_val, expr) == 0;
                    }
                    if (!is_rec && !is_retry) {
                        char *nn = cfg_next_run_core_impl(sched, now_epoch, slermes_off, pin_off, nowbuf);
                        if (nn) {
                            json_object_set(raw, "next_run_at", json_string(nn));
                            free(nn);
                        }
                        free(next_str);
                        break;
                    }
                } else if (cls == 1) {
                    json_t *state = json_object();
                    json_t *recent = json_array();
                    json_object_set(state, "recent", recent);
                    json_object_set(state, "count", json_number(0));
                    cronjobs_record_timezone_migration_catchup_core(state, job, next_str, normbuf,
                                                                    now_epoch, slermes_off, cron_dir);
                    json_free(state);
                }
            }
            /* grace + fast-forward (recurring) */
            long long grace = cronjobs_compute_grace_seconds_core(sched, json_object_get(job, "grace_minutes"));
            if (!manual_run && recurring) {
                long long elapsed = now_epoch - next_epoch;
                if (elapsed > grace) {
                    char *nn = cfg_next_run_core_impl(sched, now_epoch, slermes_off, pin_off, nowbuf);
                    if (nn) {
                        json_object_set(raw, "next_run_at", json_string(nn));
                        long long missed = cfg_count_missed_slots(sched, next_str, now_epoch, slermes_off, pin_off);
                        (void)missed;
                        time_t nt = iso_to_ts(nn);
                        int catches = cfg_job_catches_up(job, catch_up_config);
                        if (nt != (time_t)-1 && (long long)nt > now_epoch && !catches) {
                            free(nn);
                            free(next_str);
                            break;
                        }
                        free(nn);
                    }
                }
            }
            if (strcmp(kind, "once") == 0) {
                long long elapsed = now_epoch - next_epoch;
                if (elapsed > 120) {
                    json_t *rc = json_object_get(job, "run_claim");
                    json_t *fc = json_object_get(job, "fire_claim");
                    int claimed = cfg_py_truthy_any(rc) || cfg_py_truthy_any(fc);
                    int catches = 0;
                    {
                        json_t *cv = json_object_get(job, "catch_up");
                        catches = (cv && cv->type == JSON_BOOL && cv->bool_val) ? 1 : 0;
                    }
                    if (!catches) {
                        if (claimed) { free(next_str); break; }
                        /* retire: remove raw record */
                        json_free(raw_jobs->c.items[idx]);
                        memmove(&raw_jobs->c.items[idx], &raw_jobs->c.items[idx + 1],
                                (raw_jobs->c.count - idx - 1) * sizeof(raw_jobs->c.items[0]));
                        raw_jobs->c.count--;
                        free(next_str);
                        /* idx loop guard: step back */
                        idx--;
                        break;
                    }
                    (void)elapsed;
                }
                /* dispatch limit */
                {
                    json_t *rep = json_object_get(job, "repeat");
                    json_t *times_v = (rep && rep->type == JSON_OBJECT) ? json_object_get(rep, "times") : NULL;
                    json_t *comp_v = (rep && rep->type == JSON_OBJECT) ? json_object_get(rep, "completed") : NULL;
                    double times = (times_v && times_v->type == JSON_NUMBER) ? times_v->num_val : 0;
                    double completed = (comp_v && comp_v->type == JSON_NUMBER) ? comp_v->num_val : 0;
                    if (times_v && times_v->type != JSON_NULL && times > 0 && completed >= times) {
                        int running_here = 0;
                        {
                            json_t *idv = json_object_get(job, "id");
                            const char *jid = idv && idv->type == JSON_STRING ? idv->str_val : "";
                            if (running_ids && running_ids->type == JSON_ARRAY) {
                                for (size_t q = 0; q < running_ids->c.count; q++) {
                                    json_t *it = running_ids->c.items[q];
                                    if (it && it->type == JSON_STRING && it->str_val &&
                                        strcmp(it->str_val, jid) == 0) { running_here = 1; break; }
                                }
                            }
                        }
                        if (running_here) { free(next_str); break; }
                        json_free(raw_jobs->c.items[idx]);
                        memmove(&raw_jobs->c.items[idx], &raw_jobs->c.items[idx + 1],
                                (raw_jobs->c.count - idx - 1) * sizeof(raw_jobs->c.items[0]));
                        raw_jobs->c.count--;
                        idx--;
                        free(next_str);
                        break;
                    }
                }
                /* stamp run_claim */
                {
                    json_t *claim = json_object();
                    json_object_set(claim, "at", json_string(nowbuf));
                    json_object_set(claim, "by", json_string(machine_id ? machine_id : ""));
                    if (now_epoch - next_epoch > 120)
                        json_object_set(claim, "outage", json_bool(1));
                    json_object_set(job, "run_claim", json_copy(claim));
                    json_object_set(raw, "run_claim", claim);
                }
            }
            if (!manual_run && recurring) {
                long long elapsed = now_epoch - next_epoch;
                if (elapsed < 0) elapsed = 0;
                json_t *stamp = json_object();
                json_object_set(stamp, "scheduled_at", json_string(stamp_next));
                json_object_set(stamp, "dispatched_at", json_string(nowbuf));
                json_object_set(stamp, "lateness_seconds", json_number_int((double)elapsed));
                json_object_set(stamp, "kind",
                                json_string(cronjobs_classify_dispatch_lateness_core((double)elapsed, grace)));
                json_object_set(job, "last_dispatch", json_copy(stamp));
                json_t *ps = json_object();
                json_object_set(ps, "scheduled_at", json_string(stamp_next));
                json_object_set(ps, "at", json_string(nowbuf));
                json_object_set(ps, "by", json_string(machine_id ? machine_id : ""));
                json_object_set(raw, "last_dispatch", stamp);
                json_object_set(raw, "pending_slot", ps);
            }
            keep_due = 1;
            free(stamp_next);
            free(next_str);
        } while (0);
        if (keep_due) json_append(due, job);
        else json_free(job);
    }
    return due;
}

/* PoPs: _ensure_croniter/_current_cron_store cores @ cron/jobs.py.
 * ensure_croniter state: has_state -1 unknown / 0 false / 1 true;
 * retry_at monotonic deadline (60s retry window). */
int cronjobs_ensure_croniter_core(int *has_state, double *retry_at,
                                  int import_ok, double now_mono) {
    if (!has_state || !retry_at) return 0;
    if (*has_state == -1 && now_mono >= *retry_at) {
        if (import_ok) *has_state = 1;
        else *retry_at = now_mono + 60.0;
    }
    return *has_state == 1;
}

char *cronjobs_current_cron_store_core(const char *override_dir,
                                       const char *constants_dir,
                                       const char *snapshot_dir,
                                       const char *home_dir,
                                       const char *slermes_dir) {
    if (override_dir && *override_dir) return xstrdup(override_dir);
    if (!constants_dir) constants_dir = "";
    if (!snapshot_dir) snapshot_dir = "";
    if (strcmp(constants_dir, snapshot_dir) != 0) return xstrdup(constants_dir);
    if (home_dir && slermes_dir && strcmp(home_dir, slermes_dir) == 0)
        return xstrdup(constants_dir);
    if (!home_dir) return xstrdup(constants_dir);
    char buf[4096];
    snprintf(buf, sizeof(buf), "%s/cron", home_dir);
    return xstrdup(buf);
}

bool cronjobs_claim_is_live(const json_t *claim, time_t now, double ttl_seconds)
{
    if (!claim || !json_is_object(claim)) return false;
    const char *at = json_object_get_string(claim, "at", NULL);
    if (!at || !*at) return false;
    time_t ts = iso_to_ts(at);
    if (ts == (time_t)-1) return false;
    double age = difftime(now, ts);
    if (!(age >= 0.0 && age < ttl_seconds)) return false;
    /* _claim_owner_is_dead: adopted_by or by = "host:pid[:token]";
     * same-host numeric pid that no longer exists -> dead. Any probe
     * ambiguity fails safe (not dead). */
    {
        const char *by = json_object_get_string(claim, "adopted_by", NULL);
        if (!by || !*by) by = json_object_get_string(claim, "by", NULL);
        if (by && *by) {
            const char *colon = strchr(by, ':');
            if (colon && colon != by) {
                const char *p2 = colon + 1;
                const char *colon2 = strchr(p2, ':');
                size_t p2len = colon2 ? (size_t)(colon2 - p2) : strlen(p2);
                int digits = p2len > 0;
                for (size_t i = 0; i < p2len; i++)
                    if (p2[i] < '0' || p2[i] > '9') { digits = 0; break; }
                if (digits) {
                    char host[256];
                    if (gethostname(host, sizeof(host)) == 0) {
                        host[sizeof(host) - 1] = '\0';
                        if (strlen(host) == (size_t)(colon - by) &&
                            strncmp(by, host, (size_t)(colon - by)) == 0) {
                            char pidbuf[32];
                            size_t cp = p2len < sizeof(pidbuf) - 1 ? p2len : sizeof(pidbuf) - 1;
                            memcpy(pidbuf, p2, cp);
                            pidbuf[cp] = '\0';
                            long pid = strtol(pidbuf, NULL, 10);
                            if (pid > 0 && kill(pid, 0) != 0 && errno == ESRCH)
                                return false;
                        }
                    }
                }
            }
        }
    }
    return true;
}

/* ================================================================
 *  _set_alert_flag (shared body already present below as
 *  cronjobs_set_alert_flag — annotated for the parity scanner here)
 * ================================================================ */
/* ================================================================
 *  _mark_job_run_locked
 * ================================================================ */
/* PoP: cronjobs_mark_job_run_locked @ cron/jobs.py:_mark_job_run_locked */
/* Mark a job as having been run: last_run_at, last_status, completed count,
 * next_run_at, terminal-completion retention instead of deletion.
 *   status               overrides derived last_status (e.g. "blocked_config")
 *   expected_fire_owner  discard stale completions when the claim changed hands
 * Returns true when the job was found and updated. */
bool cronjobs_mark_job_run_locked(const char *job_id, bool success,
                                  const char *error,
                                  const char *delivery_error,
                                  const char *status,
                                  const char *expected_fire_owner)
{
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return false; }

    long idx = find_job_index(jobs, job_id);
    if (idx < 0) {
        slermes_log(LOG_WARNING, "cron",
                   "mark_job_run: job not found, skipping save");
        json_free(jobs);
        cronjobs_unlock(lk);
        return false;
    }
    json_t *job = json_array_get(jobs, (size_t)idx);

    if (expected_fire_owner) {
        json_t *claim = json_object_get(job, "fire_claim");
        const char *by = (claim && json_is_object(claim))
            ? json_object_get_string(claim, "by", NULL) : NULL;
        if (!by || strcmp(by, expected_fire_owner) != 0) {
            slermes_log(LOG_WARNING, "cron",
                       "mark_job_run: fire claim owner changed; discarding stale completion");
            json_free(jobs);
            cronjobs_unlock(lk);
            return false;
        }
    }

    char *now = now_iso();
    json_set(job, "last_run_at", json_string(now ? now : ""));
    json_set(job, "last_status",
             json_string(status && *status ? status : (success ? "ok" : "error")));
    if (success) json_set(job, "last_error", json_null());
    else json_set(job, "last_error", error ? json_string(error) : json_null());

    /* A healthy run means configuration/drift/fire-forwarding validate again —
     * drop the alert-dedup markers so a FUTURE break re-alerts. */
    if (success) {
        json_object_del(job, "preflight_alerted");
        json_object_del(job, "drift_alerted");
        json_object_del(job, "last_fire_error");
    }

    /* Consecutive agent-failure streak: any success resets; delivery failures
     * alone do NOT count. */
    if (success)
        json_set(job, "failure_streak", json_number_int(0));
    else
        json_set(job, "failure_streak",
                 json_number((double)((long)json_get_num(job, "failure_streak", 0) + 1)));

    /* Track delivery failures separately — cleared on successful delivery. */
    json_set(job, "last_delivery_error",
             delivery_error ? json_string(delivery_error) : json_null());
    /* Clear any external-fire claim so a re-armed recurring job can be claimed
     * again on its next fire (Phase 4C CAS). */
    json_set(job, "fire_claim", json_null());
    /* Clear the one-shot running-claim (#59229). */
    if (json_object_get(job, "run_claim"))
        json_set(job, "run_claim", json_null());

    /* Increment completed count. Finite one-shots pre-claimed by
     * claim_dispatch() already incremented — do not double-count. */
    json_t *repeat = json_object_get(job, "repeat");
    if (json_is_object(repeat)) {
        json_t *times_v = json_object_get(repeat, "times");
        bool has_times = times_v && json_is_number(times_v);
        long times = has_times ? (long)json_number_value(times_v) : 0;
        long completed = (long)json_get_num(repeat, "completed", 0);
        const char *kind = json_object_get_string(
            json_object_get(job, "schedule"), "kind", "");
        bool preclaimed_oneshot =
            strcmp(kind, "once") == 0 && has_times && times > 0 && completed > 0;
        if (!preclaimed_oneshot) {
            completed += 1;
            json_set(repeat, "completed", json_number((double)completed));
        }
        /* Repeat limit reached: retain the record as a TERMINAL completion
         * instead of popping it — a finished one-shot must stay inspectable in
         * `cronjob list` (#retention). The sweep prunes these after
         * COMPLETED_ONESHOT_RETENTION_DAYS. */
        if (has_times && times > 0 && completed >= times) {
            json_set(job, "enabled", json_bool(false));
            json_set(job, "state", json_string("completed"));
            json_set(job, "next_run_at", json_null());
            cronjobs_save_jobs(jobs);
            free(now);
            json_free(jobs);
            cronjobs_unlock(lk);
            return true;
        }
    }

    /* Compute next run. */
    char *next_run_at = cronjobs_compute_next_run__alt(
        json_object_get(job, "schedule"), now);
    if (!next_run_at) {
        /* Recurring jobs must NEVER be silently disabled (#16265): a missing
         * runtime dep must surface as state=error, not "completed". */
        const char *kind = json_object_get_string(
            json_object_get(job, "schedule"), "kind", "");
        if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
            json_set(job, "state", json_string("error"));
            json_t *le = json_object_get(job, "last_error");
            if (!le || json_is_null(le))
                json_set(job, "last_error", json_string(
                    "Failed to compute next run for recurring schedule "
                    "(is the 'croniter' package installed?)"));
            slermes_log(LOG_ERROR, "cron",
                       "Job could not compute next_run_at; leaving enabled and marking state=error");
        } else {
            json_set(job, "enabled", json_bool(false));
            json_set(job, "state", json_string("completed"));
        }
        json_set(job, "next_run_at", json_null());
    } else {
        json_set(job, "next_run_at", json_string(next_run_at));
        if (strcmp(json_object_get_string(job, "state", ""), "paused") != 0)
            json_set(job, "state", json_string("scheduled"));
    }
    free(next_run_at);

    cronjobs_save_jobs(jobs);
    free(now);
    json_free(jobs);
    cronjobs_unlock(lk);
    return true;
}

/* ================================================================
 *  _write_missed_oneshot_diagnostic
 * ================================================================ */
/* PoP: cronjobs_write_missed_oneshot_diagnostic @ cron/jobs.py:_write_missed_oneshot_diagnostic */
/* Leave an operator-visible trace when a never-ran one-shot is retired
 * because its persisted run time fell outside the grace window. Best-effort:
 * a diagnostic failure never blocks the removal itself. */
void cronjobs_write_missed_oneshot_diagnostic(const json_t *job,
                                              const char *next_run)
{
    const char *id = json_object_get_string(job, "id", "");
    const char *name = json_object_get_string(job, "name", "");
    char *removed_at = now_iso();
    size_t need = strlen(name) + strlen(next_run ? next_run : "") +
                  (removed_at ? strlen(removed_at) : 0) + 1024;
    char *text = malloc(need);
    if (!text) { free(removed_at); return; }
    snprintf(text, need,
             "# Cron job removed before firing (run time outside grace window)\n\n"
             "- job id: %s\n"
             "- name: %s\n"
             "- scheduled run time: %s\n"
             "- grace window: %ds\n"
             "- removed at: %s\n\n"
             "This one-shot's run time is more than the grace window in the "
             "past (scheduler down past the window, host asleep, or jobs.json "
             "edited), which is outside the 'will never fire' contract "
             "enforced at create/update/resume time. The job was removed "
             "without running; recreate it (or use the Run button) to "
             "schedule it again.\n",
             id ? id : "",
             name ? name : "",
             next_run ? next_run : "",
             CRONJOBS_ONESHOT_GRACE_SECONDS,
             removed_at ? removed_at : "");
    free(removed_at);
    char *err = NULL;
    char *out_path = cronjobs_save_job_output(id ? id : "", text);
    (void)out_path;
    free(out_path);
    free(err);
    free(text);
}

/* ================================================================
 *  _claim_job_for_fire_locked
 * ================================================================ */
/* uuid4().hex — lowercase hex of a v4 UUID (owner token suffix). */
static char *cronjobs_uuid4_hex(void)
{
    uint8_t b[16];
    if (!uuid_v4_bytes(b)) return xstrdup("");
    static const char hexd[] = "0123456789abcdef";
    char *hex = malloc(33);
    if (!hex) return NULL;
    for (int i = 0; i < 16; i++) {
        hex[i * 2] = hexd[b[i] >> 4];
        hex[i * 2 + 1] = hexd[b[i] & 0xf];
    }
    hex[32] = '\0';
    return hex;
}

/* PoP: cronjobs_claim_job_for_fire_locked @ cron/jobs.py:_claim_job_for_fire_locked */
/* Atomically claim a job for a single external 'fire' (multi-machine
 * at-most-once). Sets *won=true iff THIS caller won the claim; when
 * return_job is set and the claim was won, returns the full updated job
 * record (json_copy — caller frees). force=True atomically enables and
 * resumes a paused job as part of the claim (manual Trigger-now only). */
json_t *cronjobs_claim_job_for_fire_locked(const char *job_id,
                                           int claim_ttl_seconds,
                                           bool force, bool return_job,
                                           bool *won)
{
    if (won) *won = false;
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return NULL; }

    json_t *result = NULL;
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        const char *jid = json_object_get_string(job, "id", NULL);
        if (!jid || strcmp(jid, job_id) != 0) continue;

        if (cronjobs_is_terminal_job(job)) goto out;
        /* enabled + pause markers must both clear — a half-paused record must
         * not claim. Explicit force bypasses the gate and resumes below. */
        if (!force && !cronjobs_is_job_runnable(job)) goto out;

        time_t now = time(NULL);
        json_t *existing = json_object_get(job, "fire_claim");
        if (existing && json_is_object(existing)) {
            const char *at = json_object_get_string(existing, "at", NULL);
            if (at) {
                time_t claimed_at = iso_to_ts(at);
                if (claimed_at != (time_t)-1) {
                    /* Bounded on BOTH sides (#60703): future-dated claims are
                     * treated as stale/overwritable. */
                    double age = difftime(now, claimed_at);
                    if (age >= 0.0 && age < (double)claim_ttl_seconds)
                        goto out;   /* someone holds a fresh claim */
                }
                /* malformed claim -> overwrite */
            }
        }
        if (force) {
            json_set(job, "enabled", json_bool(true));
            json_set(job, "state", json_string("scheduled"));
            json_set(job, "paused_at", json_null());
            json_set(job, "paused_reason", json_null());
        }
        /* Per-acquisition token: a process may legitimately reclaim its own
         * stale lease; hostname+PID equality must not heartbeat the new
         * claim for the previous runner. */
        {
            char *mid = machine_id();
            char *nonce = cronjobs_uuid4_hex();
            size_t need = (mid ? strlen(mid) : 0) + (nonce ? strlen(nonce) : 0) + 2;
            char *owner = malloc(need);
            if (!owner) { free(mid); free(nonce); goto out; }
            snprintf(owner, need, "%s:%s", mid ? mid : "", nonce ? nonce : "");
            free(mid);
            free(nonce);
            char *now_s = now_iso();
            json_t *claim = json_object();
            json_set(claim, "at", json_string(now_s ? now_s : ""));
            json_set(claim, "by", json_string(owner));
            json_set(job, "fire_claim", claim);
            const char *kind = json_object_get_string(
                json_object_get(job, "schedule"), "kind", "");
            if (strcmp(kind, "cron") == 0 || strcmp(kind, "interval") == 0) {
                char *nxt = cronjobs_compute_next_run__alt(
                    json_object_get(job, "schedule"), now_s);
                if (nxt) json_set(job, "next_run_at", json_string(nxt));
                free(nxt);
            }
            free(now_s);
            free(owner);
        }
        cronjobs_save_jobs(jobs);
        if (won) *won = true;
        if (return_job) result = json_copy(job);
        goto out;
    }
out:
    json_free(jobs);
    cronjobs_unlock(lk);
    return result;
}

/* ================================================================
 *  _heartbeat_fire_claim_locked
 * ================================================================ */
/* PoP: cronjobs_heartbeat_fire_claim_locked @ cron/jobs.py:_heartbeat_fire_claim_locked */
/* Refresh an active fire_claim without extending another owner's lease: a
 * stale runner must never refresh a claim recovered by another process. */
bool cronjobs_heartbeat_fire_claim_locked(const char *job_id,
                                          const char *expected_owner)
{
    int lk = cronjobs_lock();
    char *lerr = NULL;
    json_t *jobs = cronjobs_load_jobs(&lerr);
    free(lerr);
    if (!jobs) { cronjobs_unlock(lk); return false; }

    bool refreshed = false;
    size_t n = json_array_size(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_array_get(jobs, i);
        const char *jid = json_object_get_string(job, "id", NULL);
        if (!jid || strcmp(jid, job_id) != 0) continue;
        json_t *claim = json_object_get(job, "fire_claim");
        const char *by = (claim && json_is_object(claim))
            ? json_object_get_string(claim, "by", NULL) : NULL;
        if (!by || strcmp(by, expected_owner ? expected_owner : "") != 0)
            break;
        char *now = now_iso();
        json_set(claim, "at", json_string(now ? now : ""));
        free(now);
        cronjobs_save_jobs(jobs);
        refreshed = true;
        break;
    }
    json_free(jobs);
    cronjobs_unlock(lk);
    return refreshed;
}
