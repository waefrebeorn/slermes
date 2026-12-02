/*
 * port_cron_monitor.c — Monitor-mode cron support (port of cron/monitor.py).
 *
 * A monitor job attaches a cheap monitor source (monitor_script or
 * monitor_url) to an ordinary LLM cron job. Each tick the source runs FIRST
 * and its exact output bytes are hashed against the last agent-triggering
 * tick:
 *
 *   unchanged → suppressed (silent no_change tick); no LLM, no delivery.
 *   changed or first run → MONITOR CHANGE DETECTED context block injected.
 *   source failure → ERROR (never a change); stored hash left untouched.
 *
 * Reuses scheduler_run_job_script() for the script source and libhttp for
 * the URL source; libhash for sha256. Mirrors cron/monitor.py verbatim.
 */

#include "cron_monitor.h"

#include "hermes_logger.h"
#include "hermes_json.h"
#include "cron_jobs.h"   /* cronjobs_job_output_dir, cronjobs_update_job, now_iso */
#include "hash.h"
#include "libhttp/http.h"
#include "difflib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>

/* Re-declare the scheduler helper we link against (no public header). */
bool scheduler_run_job_script(const char *script_path, const char *workdir,
                              char **output_out);

/* Mirror constants (cron/monitor.py). */
#define CRON_MONITOR_MAX_DIFF_CHARS  4000
#define CRON_MONITOR_MAX_OUTPUT_CHARS 8000
#define CRON_MONITOR_URL_TIMEOUT_SEC 30
#define CRON_MONITOR_MAX_URL_BYTES   (256 * 1024)
#define CRON_MONITOR_SNAPSHOT_NAME  "monitor_last_output.txt"

/* ── Snapshot path ────────────────────────────────────────────────── */
/* PoP: monitor_snapshot_path @ cron/monitor.py:_snapshot_path */
static char *monitor_snapshot_path(const char *job_id) {
    char *err = NULL;
    char *dir = cronjobs_job_output_dir(job_id, &err);
    if (!dir) { free(err); return NULL; }
    char *p = malloc(strlen(dir) + 1 + strlen(CRON_MONITOR_SNAPSHOT_NAME) + 1);
    if (p) snprintf(p, strlen(dir) + 1 + strlen(CRON_MONITOR_SNAPSHOT_NAME) + 1,
                    "%s/%s", dir, CRON_MONITOR_SNAPSHOT_NAME);
    free(dir);
    return p;
}

/* ── Hash ─────────────────────────────────────────────────────────── */
/* PoP: cron_monitor_hash_output @ cron/monitor.py:hash_monitor_output */
char *cron_monitor_hash_output(const char *output) {
    if (!output) return hash_sha256_hex((const unsigned char *)"", 0);
    return hash_sha256_hex((const unsigned char *)output, strlen(output));
}

/* ── Source execution ─────────────────────────────────────────────── */

/* PoP: fetch_monitor_url @ cron/monitor.py:_fetch_monitor_url */
/* Bounded GET of a monitor URL. Returns true+body on 2xx. */
 bool fetch_monitor_url(const char *url, char **out) {
    if (!url) { if (out) *out = NULL; return false; }
    const char *l = strchr(url, ':');
    char scheme[16];
    if (l && (size_t)(l - url) < sizeof(scheme)) {
        memcpy(scheme, url, (size_t)(l - url));
        scheme[l - url] = '\0';
    } else { scheme[0] = '\0'; }
    char lc[16];
    for (size_t i = 0; scheme[i]; i++) lc[i] = (char)tolower((unsigned char)scheme[i]);
    lc[sizeof(scheme)-1] = '\0';
    if (strcmp(lc, "http") != 0 && strcmp(lc, "https") != 0) {
        if (out) *out = NULL;
        return false;
    }
    http_t *h = http_new(CRON_MONITOR_URL_TIMEOUT_SEC);
    if (!h) { if (out) *out = NULL; return false; }
    http_resp_t *r = http_get(h, url, "User-Agent: hermes-cron-monitor");
    bool ok = false;
    if (r && r->status >= 200 && r->status < 300 && r->body) {
        /* Cap at MAX_URL_BYTES (matches Python resp.read(MAX_URL_BYTES+1)). */
        size_t blen = r->body_len ? r->body_len : strlen(r->body);
        char *body = malloc(blen + 1);
        if (body) {
            memcpy(body, r->body, blen);
            body[blen < CRON_MONITOR_MAX_URL_BYTES ? blen : CRON_MONITOR_MAX_URL_BYTES] = '\0';
            if (out) *out = body;
            ok = true;
        }
    }
    if (r) { /* free resp */ }
    http_free(h);
    return ok;
}

/* PoP: cron_monitor_run_source @ cron/monitor.py:_run_monitor_source */
/* Run the job's monitor source; (ok, output) where output is malloc'd. */
bool cron_monitor_run_source(const char *script, const char *url,
                             const char *workdir, char **output) {
    if (output) *output = NULL;
    if (script && *script)
        return scheduler_run_job_script(script, workdir, output);
    if (url && *url)
        return fetch_monitor_url(url, output);
    return false;
}

/* True iff a non-NULL, non-whitespace-only string has content after strip. */
static bool cron_monitor_strip_has_nonempty(const char *s);

/* PoP: cron_monitor_has @ cron/monitor.py:job_has_monitor */
bool cron_monitor_has(const char *monitor_script, const char *monitor_url) {
    /* Python: (monitor_script or "").strip() — strip whitespace first. */
    const char *s = monitor_script ? monitor_script : "";
    const char *u = monitor_url    ? monitor_url    : "";
    return cron_monitor_strip_has_nonempty(s) || cron_monitor_strip_has_nonempty(u);
}

/* True iff a non-NULL, non-whitespace-only string has content after strip. */
static bool cron_monitor_strip_has_nonempty(const char *s) {
    if (!s) return false;
    while (*s && isspace((unsigned char)*s)) s++;
    if (!*s) return false;
    const char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    return end > s;
}

/* ── Diff ─────────────────────────────────────────────────────────── */

/* PoP: cron_monitor_build_diff @ cron/monitor.py:build_monitor_diff */
char *cron_monitor_build_diff(const char *old, const char *new_out) {
    /* Reuse libdifflib's faithful unified_diff (Myers/LCS). It emits
     * "--- original\n+++ modified\n" headers; cron/monitor.py pins
     * fromfile="previous"/tofile="current" via difflib.unified_diff(...,
     * lineterm=""). Rewrite the two header lines to match the Python
     * contract, then cap at MAX_DIFF_CHARS (mirrors the truncation slice). */
    char *diff = difflib_unified_diff(old, new_out, 3);
    if (!diff) return strdup("");

    const char *from = "--- previous\n";
    const char *to   = "+++ current\n";
    /* difflib_unified_diff always emits the "--- original / +++ modified"
     * header pair even for identical/no-change input. Python's
     * difflib.unified_diff yields NO lines when sequences are identical
     * (only hunk groups with changes; the headers are part of the first
     * yield which never happens for equal inputs). So: skip both header
     * lines and, if there is no hunk body, return "". */
    const char *nl1 = strchr(diff, '\n');
    const char *nl2 = nl1 ? strchr(nl1 + 1, '\n') : NULL;
    const char *body = nl2 ? nl2 + 1 : diff;

    /* Identical input -> no hunk body -> Python returns "". */
    if (body[0] == '\0') {
        free(diff);
        return strdup("");
    }

    size_t blen = strlen(body);
    size_t full = strlen(from) + strlen(to) + blen;
    char *joined = malloc(full + 1);
    if (!joined) { free(diff); return NULL; }
    size_t j = 0;
    memcpy(joined + j, from, strlen(from)); j += strlen(from);
    memcpy(joined + j, to,   strlen(to));   j += strlen(to);
    memcpy(joined + j, body, blen); j += blen;
    joined[j] = 0;
    /* Python joins the lines (no trailing newline) and THEN caps the whole string at 4000 chars.
     * Capping the body alone and prepending the 26-char header pair produced 4047-char output where
     * Python produced 4021 -- a different cut, so the visible tail of a truncated diff disagreed. */
    while (j > 0 && joined[j-1] == '\n') j--;
    joined[j] = 0;
    size_t cap_len = strlen(joined);
    const char *trunc = "\n... [diff truncated]";
    int cut = cap_len > CRON_MONITOR_MAX_DIFF_CHARS;
    size_t out_len = (cut ? CRON_MONITOR_MAX_DIFF_CHARS : cap_len) + (cut ? strlen(trunc) : 0);
    char *out = malloc(out_len + 1);
    if (!out) { free(joined); free(diff); return NULL; }
    memcpy(out, joined, cut ? CRON_MONITOR_MAX_DIFF_CHARS : cap_len);
    if (cut) memcpy(out + CRON_MONITOR_MAX_DIFF_CHARS, trunc, strlen(trunc));
    out[out_len] = 0;
    free(joined);
    free(diff);
    return out;
}

/* ── Context block + main entry ────────────────────────────────────── */

/* PoP: monitor_read_last_output @ cron/monitor.py:_read_last_output */
static char *monitor_read_last_output(const char *job_id) {
    char *path = monitor_snapshot_path(job_id);
    if (!path) return strdup("");
    FILE *f = fopen(path, "rb");
    free(path);
    if (!f) return strdup("");
    char *buf = NULL; size_t cap = 0; size_t n = 0;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (n + 1 >= cap) { cap = cap ? cap * 2 : 256; buf = realloc(buf, cap); }
        buf[n++] = (char)c;
    }
    fclose(f);
    if (buf) buf[n] = '\0';
    return buf ? buf : strdup("");
}

/* PoP: monitor_write_last_output @ cron/monitor.py:_write_last_output */
static void monitor_write_last_output(const char *job_id, const char *output) {
    char *path = monitor_snapshot_path(job_id);
    if (!path) return;
    /* cronjobs_save_job_output creates the output dir; reuse its mkdir -p. */
    char *err = NULL;
    char *dir = cronjobs_job_output_dir(job_id, &err);
    if (dir) {
#ifdef _WIN32
        _mkdir(dir);
#else
        mkdir(dir, 0700);
#endif
        free(dir);
    }
    free(err);
    FILE *f = fopen(path, "wb");
    free(path);
    if (!f) return;
    if (output) fwrite(output, 1, strlen(output), f);
    fclose(f);
}

/* PoP: monitor_persist @ cron/monitor.py:_persist_monitor_state */
static void monitor_persist(const char *job_id, const char *hash, const char *output) {
    monitor_write_last_output(job_id, output);
    char *now = now_iso();
    json_t *st = json_object();
    if (st) {
        json_set(st, "last_output_hash",  json_string(hash ? hash : ""));
        json_set(st, "last_changed_at",   json_string(now ? now : ""));
        char *err = NULL;
        json_t *rep = cronjobs_update_job(job_id, st, &err);
        free(err);
        json_free(rep);
    }
    json_free(st);
    free(now);
}

/* Truncate output to MAX_OUTPUT_CHARS, appending a truncation marker. */
static char *monitor_trim_output(const char *output) {
    if (!output) return strdup("");
    size_t n = strlen(output);
    if (n <= CRON_MONITOR_MAX_OUTPUT_CHARS) return strdup(output);
    char *out = malloc(CRON_MONITOR_MAX_OUTPUT_CHARS + 32);
    if (out) {
        memcpy(out, output, CRON_MONITOR_MAX_OUTPUT_CHARS);
        strcpy(out + CRON_MONITOR_MAX_OUTPUT_CHARS, "\n... [output truncated]");
    }
    return out;
}

/* PoP: cron_monitor_check @ cron/monitor.py:check_monitor */
monitor_outcome_t cron_monitor_check(const char *job_id,
                                     const char *monitor_script,
                                     const char *monitor_url,
                                     const char *workdir,
                                     const char *last_hash,
                                     const char *last_output) {
    monitor_outcome_t out = { .ok = false, .changed = false, .first_run = false,
                              .context_block = NULL, .error = NULL };

    char *source_out = NULL;
    bool source_ok = cron_monitor_run_source(monitor_script, monitor_url, workdir, &source_out);
    if (!source_ok) {
        out.ok = false;
        out.error = source_out ? source_out : strdup("monitor source failed");
        return out;
    }

    char *new_hash = cron_monitor_hash_output(source_out);

    bool first_run = (last_hash == NULL) || (*last_hash == '\0');
    bool changed = first_run || (new_hash && last_hash && strcmp(new_hash, last_hash) != 0);

    if (!changed) {
        free(new_hash);
        free(source_out);
        out.ok = true;
        return out;  /* suppressed: no agent run */
    }

    char *old_out = first_run ? strdup("") : strdup(last_output ? last_output : "");
    char *shown = monitor_trim_output(source_out);
    char *diff = cron_monitor_build_diff(old_out, source_out);

    /* Context block (exact bytes match the Python f-strings). */
    const char *header = first_run
        ? "## Monitor Baseline (first run)\n\n"
          "This is the first observation of the monitored source — there is "
          "no previous output to diff against.\n\n"
          "### Current output\n\n```\n"
        : "## MONITOR CHANGE DETECTED\n\n"
          "The monitored source's output changed since the last run.\n\n"
          "### Diff (previous → current)\n\n```diff\n";
    const char *closer = first_run ? "\n```\n" : "\n```\n\n### Current output\n\n```\n";

    size_t hlen = strlen(header), clen = strlen(closer);
    size_t dlen = diff ? strlen(diff) : 0;
    size_t slen = shown ? strlen(shown) : 0;
    char *block = malloc(hlen + dlen + clen + slen + 16);
    if (block) {
        size_t o = 0;
        o += snprintf(block + o, hlen + dlen + clen + slen + 16 - o, "%s", header);
        o += snprintf(block + o, hlen + dlen + clen + slen + 16 - o, "%s", diff ? diff : "");
        o += snprintf(block + o, hlen + dlen + clen + slen + 16 - o, "%s", closer);
        o += snprintf(block + o, hlen + dlen + clen + slen + 16 - o, "%s\n```\n", shown ? shown : "");
        out.context_block = block;
    }

    /* Persist hash + snapshot BEFORE returning (detection is the state boundary). */
    monitor_persist(job_id, new_hash, source_out);

    free(new_hash); free(source_out); free(old_out); free(shown); free(diff);
    out.ok = true;
    out.changed = true;
    out.first_run = first_run;
    return out;
}

/* PoP: cron_monitor_u_job_has_monitor @ cron/monitor.py:job_has_monitor */
/* bool((job["monitor_script"] or "").strip() or (job["monitor_url"] or "").strip()) */
static const char *_jm_trim(const char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r' || *s == '\f' || *s == '\v') s++;
    return s;
}
static int _jm_nonempty(json_t *v) {
    if (!v || json_is_null(v)) return 0;
    if (!json_is_string(v)) return 0;   /* python .strip() raises on non-str; mirrors "not a monitor" */
    const char *p = _jm_trim(v->str_val ? v->str_val : "");
    return p[0] ? 1 : 0;
}
int cron_monitor_u_job_has_monitor(const char *arg) {
    json_t *o = arg ? json_parse(arg, NULL) : NULL;
    if (!o || !json_is_object(o)) { if (o) json_free(o); return 0; }
    int hit = _jm_nonempty(json_obj_get(o, "monitor_script")) || _jm_nonempty(json_obj_get(o, "monitor_url"));
    json_free(o);
    return hit;
}

/* PoP: cron_monitor_u_hash_monitor_output @ cron/monitor.py:hash_monitor_output */
/* hashlib.sha256(output.encode("utf-8", errors="replace")).hexdigest() -- exact
 * UTF-8 bytes, no normalization. */
#include "crypto.h"

/* lowercase hex of a 32-byte digest; n = number of BYTES to emit (16 or 12 or 32). */
static void _hx_hex(const unsigned char *d, char *out, int n) {
    static const char *H = "0123456789abcdef";
    for (int i = 0; i < n; i++) { out[2*i] = H[(d[i] >> 4) & 15]; out[2*i+1] = H[d[i] & 15]; }
    out[2*n] = 0;
}
char *cron_monitor_u_hash_monitor_output(const char *arg) {
    const char *s = arg ? arg : "";
    unsigned char d[32]; char *out = malloc(65);
    crypto_sha256((const unsigned char *)s, strlen(s), d);
    _hx_hex(d, out, 32);
    return out;
}
