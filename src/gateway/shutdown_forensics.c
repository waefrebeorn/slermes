#include "slermes_posix_compat.h"
/*
 * shutdown_forensics.c — Capture context when the gateway receives SIGTERM/SIGINT.
 *
 * Port of Python gateway/shutdown_forensics.py.
 *
 * The shutdown_signal_handler runs synchronously inside the event loop.
 * This module provides a fast (<10ms) non-blocking probe that returns a
 * structured dict, plus a fire-and-forget spawn_async_diagnostic that runs
 * as a detached subprocess so it can't block teardown even if /proc is wedged.
 */

#include "slermes_core_types.h"
#include "slermes_gateway_forensics.h"
#include "slermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include "noc_w5_slermesconst_b6148b.h"

/* ================================================================
 *  Internal: signal name lookup
 *  Port of Python _signal_name()
 * ================================================================ */

/* PoP: forensics_signal_name @ gateway/shutdown_forensics.py:_signal_name */

/* exported: the water-cup gate must exercise THIS function, not a traced copy in the harness.
 * (It was static, which is exactly why harness.c carried a duplicate switch and drifted.) */
const char *forensics_signal_name(int sig, char *buf, size_t buf_size) {
    /* Python builds its table at import time:
     *     {int(getattr(signal, _name)): _name for _name in
     *      ("SIGTERM","SIGINT","SIGHUP","SIGQUIT","SIGUSR1","SIGUSR2")
     *      if getattr(signal, _name, None) is not None}
     * so a signal is only named if THAT interpreter defines it. CPython's Windows signal module
     * defines only SIGINT and SIGTERM from that tuple -- measured here: _SIGNAL_NAME_BY_NUM is
     * {15:'SIGTERM', 2:'SIGINT'} -- while MinGW's headers still define SIGHUP. Mapping SIGHUP on
     * Windows therefore answered "SIGHUP" where Python answers "signal#1".
     * Mirror the interpreter, not the C library. */
#if defined(_WIN32)
    if (sig == SIGTERM) return "SIGTERM";
    if (sig == SIGINT)  return "SIGINT";
    snprintf(buf, buf_size, "signal#%d", sig);
    return buf;
#else
    switch (sig) {
        case SIGTERM: return "SIGTERM";
        case SIGINT:  return "SIGINT";
        case SIGHUP:  return "SIGHUP";
#ifdef SIGQUIT
        case SIGQUIT: return "SIGQUIT";
#endif
#ifdef SIGUSR1
        case SIGUSR1: return "SIGUSR1";
#endif
#ifdef SIGUSR2
        case SIGUSR2: return "SIGUSR2";
#endif
        default:
            snprintf(buf, buf_size, "signal#%d", sig);
            return buf;
    }
#endif
}

/* ================================================================
 *  Internal: read a single field from /proc/<pid>/status
 *  Port of Python _read_proc_field()
 * ================================================================ */

/* PoP: forensics_read_proc_field @ gateway/shutdown_forensics.py:_read_proc_field */

static char *forensics_read_proc_field(pid_t pid, const char *key) {
    char path[128];
    snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);

    FILE *f = fopen(path, "r");
    if (!f) return NULL;

    char line[256];
    char *result = NULL;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, key, strlen(key)) == 0 && line[strlen(key)] == ':') {
            const char *val = line + strlen(key) + 1;
            while (*val == ' ' || *val == '\t') val++;
            size_t len = strlen(val);
            while (len > 0 && (val[len-1] == '\n' || val[len-1] == '\r')) len--;
            result = malloc(len + 1);
            if (result) {
                memcpy(result, val, len);
                result[len] = '\0';
            }
            break;
        }
    }
    fclose(f);
    return result;
}

/* ================================================================
 *  Internal: read /proc/<pid>/cmdline as a printable string
 *  Port of Python _read_proc_cmdline()
 * ================================================================ */

/* YAGNI note: the reference _proc_summary() deliberately does NOT read
 * /proc/<pid>/cmdline (those bytes are unsafe to persist -- tokens, URIs,
 * `-e KEY=` overlays). The C port's earlier forensics_read_proc_cmdline()
 * helper was removed for parity; see PoP for _proc_summary. */

/* ================================================================
 *  Internal: compact /proc/<pid> snapshot
 *  Port of Python _proc_summary()
 * ================================================================ */

/* PoP: forensics_proc_summary @ gateway/shutdown_forensics.py:_proc_summary */

static json_node_t *forensics_proc_summary(pid_t pid) {
    json_node_t *summary = json_new_object();
    if (!summary) return NULL;

    json_object_set(summary, "pid", json_new_number(pid));

    if (pid <= 0) return summary;

    char *name = forensics_read_proc_field(pid, "Name");
    if (name) {
        json_object_set(summary, "name", json_new_string(name));
        free(name);
    }

    char *state = forensics_read_proc_field(pid, "State");
    if (state) {
        json_object_set(summary, "state", json_new_string(state));
        free(state);
    }

    char *ppid_str = forensics_read_proc_field(pid, "PPid");
    if (ppid_str) {
        json_object_set(summary, "ppid", json_new_number(atol(ppid_str)));
        free(ppid_str);
    }

    char *uid = forensics_read_proc_field(pid, "Uid");
    if (uid) {
        /* "real effective saved fs" — take first token */
        char *space = strchr(uid, ' ');
        if (space) *space = '\0';
        json_object_set(summary, "uid", json_new_string(uid));
        free(uid);
    }

    return summary;
}

/* ================================================================
 *  Fast (<10ms) snapshot of who/what is asking us to shut down
 *  Port of Python snapshot_shutdown_context()
 * ================================================================ */

/* PoP: forensics_snapshot_context @ gateway/shutdown_forensics.py:snapshot_shutdown_context */

json_node_t *forensics_snapshot_context(int received_signal) {
    json_node_t *ctx = json_new_object();
    if (!ctx) return NULL;

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    double now = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double mono = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;

    pid_t pid = getpid();
    pid_t ppid = getppid();
    char sig_buf[32];

    json_object_set(ctx, "ts", json_new_number(now));
    json_object_set(ctx, "ts_monotonic", json_new_number(mono));
    json_object_set(ctx, "signal", json_new_string(forensics_signal_name(received_signal, sig_buf, sizeof(sig_buf))));
    json_object_set(ctx, "signal_num", json_new_number(received_signal));
    json_object_set(ctx, "pid", json_new_number((int)pid));
    json_object_set(ctx, "ppid", json_new_number((int)ppid));

    /* Parent and self proc summaries */
    json_node_t *parent = forensics_proc_summary(ppid);
    if (parent) json_object_set(ctx, "parent", parent);

    json_node_t *self = forensics_proc_summary(pid);
    if (self) json_object_set(ctx, "self", self);

    /* systemd context */
    const char *invocation_id = getenv("INVOCATION_ID");
    if (invocation_id) {
        json_object_set(ctx, "systemd_invocation_id", json_new_string(invocation_id));
    }
    const char *journal_stream = getenv("JOURNAL_STREAM");
    if (journal_stream) {
        json_object_set(ctx, "systemd_journal_stream", json_new_string(journal_stream));
    }
    json_object_set(ctx, "under_systemd",
                    json_new_bool(invocation_id != NULL || ppid == 1));

    /* Load average */
    double loadavg[3];
    if (getloadavg(loadavg, 3) == 3) {
        char loadbuf[32];
        snprintf(loadbuf, sizeof(loadbuf), "%.2f", loadavg[0]);
        json_object_set(ctx, "loadavg_1m", json_new_number(loadavg[0]));
    }

    /* TracerPid check */
    char *tracer = forensics_read_proc_field(pid, "TracerPid");
    if (tracer) {
        int tracer_pid = atoi(tracer);
        if (tracer_pid > 0) {
            json_object_set(ctx, "tracer_pid", json_new_number(tracer_pid));
            json_node_t *tracer_summary = forensics_proc_summary(tracer_pid);
            if (tracer_summary) {
                json_object_set(ctx, "tracer", tracer_summary);
            }
        }
        free(tracer);
    }

    /* Takeover/planned-stop markers on disk */
    const char *slermes_home = getenv("SLERMES_HOME");
    if (slermes_home) {
        char takeover_path[1024];
        snprintf(takeover_path, sizeof(takeover_path),
                 "%s/.gateway-takeover.json", slermes_home);
        FILE *tf = fopen(takeover_path, "r");
        if (tf) {
            char raw[512] = {0};
            size_t n = fread(raw, 1, sizeof(raw) - 1, tf);
            fclose(tf);
            raw[n] = '\0';
            json_object_set(ctx, "takeover_marker", json_new_string(raw));
            /* Check if marker mentions our PID */
            char needle[64];
            snprintf(needle, sizeof(needle), "target_pid\": %d", (int)pid);
            json_object_set(ctx, "takeover_marker_for_self",
                            json_new_bool(strstr(raw, needle) != NULL));
        }
        char planned_stop_path[1024];
        snprintf(planned_stop_path, sizeof(planned_stop_path),
                 "%s/.gateway-planned-stop.json", slermes_home);
        FILE *psf = fopen(planned_stop_path, "r");
        if (psf) {
            char raw[512] = {0};
            size_t n = fread(raw, 1, sizeof(raw) - 1, psf);
            fclose(psf);
            raw[n] = '\0';
            json_object_set(ctx, "planned_stop_marker", json_new_string(raw));
        }
    }

    return ctx;
}

/* ================================================================
 *  Fire-and-forget ps-style snapshot written to log_path
 *  Port of Python spawn_async_diagnostic()
 * ================================================================ */

/* PoP: forensics_spawn_diagnostic @ gateway/shutdown_forensics.py:spawn_async_diagnostic */

int forensics_spawn_diagnostic(const char *log_path,
                                const char *signal_name,
                                int timeout_seconds) {
    if (!log_path || !signal_name) return -1;

    /* Ensure parent directory exists */
    char dir[1024];
    size_t plen = strlen(log_path);
    while (plen > 0 && log_path[plen-1] != '/') plen--;
    if (plen > 0) {
        memcpy(dir, log_path, plen);
        dir[plen] = '\0';
        struct stat st;
        if (stat(dir, &st) != 0) {
            /* mkdir -p */
            char tmp[1024];
            { char *_q = hcsstuck_shlex_quote(dir); snprintf(tmp, sizeof(tmp), "mkdir -p %s 2>/dev/null", _q ? _q : ""); free(_q); }
            system(tmp);
        }
    }

    /* Open log file in append mode */
    int fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return -1;

    /* Build the diagnostic script (the child used to build it after the fork). */
    char script[4096];
    snprintf(script, sizeof(script),
        "echo '=== shutdown diagnostic @ %s ===\n'"
        "echo '--- date ---'\ndate -u +%%Y-%%m-%%dT%%H:%%M:%%SZ\n"
        "echo '--- ps auxf (top 60 by cpu) ---'\n"
        "ps auxf --sort=-pcpu 2>/dev/null | head -60\n"
        "echo '--- pstree of self ---'\n"
        "pstree -plau %d 2>/dev/null | head -40 || true\n"
        "echo '--- /proc/loadavg ---'\n"
        "cat /proc/loadavg 2>/dev/null || true\n"
        "echo '--- recent dmesg/syslog ---'\n"
        "dmesg -T 2>/dev/null | tail -20 || journalctl --user -n 20 --no-pager 2>/dev/null | tail -20 || true\n"
        "echo '=== end ===\n'",
        signal_name, (int)getpid());
    close(fd);   /* the seam opens the log itself */

    /* Was fork + setsid + close(0) + dup2(fd) + execlp(timeout bash -c ...). The seam owns
     * detaching and the log redirect on both platforms; timeout(1) does not exist on
     * Windows, so the deadline is enforced by slermes_wait instead of a wrapper binary. */
    char *argv[4];
    argv[0] = (char *)"bash";
    argv[1] = (char *)"-c";
    argv[2] = script;
    argv[3] = NULL;
    slermes_pid_t child = slermes_spawn_detached(argv, log_path);
    if (child != (slermes_pid_t)-1 && timeout_seconds > 0) {
        int status = 0;
        if (slermes_wait(child, timeout_seconds * 1000, &status) == SLERMES_WAIT_TIMEOUT)
            slermes_kill(child);
    }
    return (child == (slermes_pid_t)-1) ? -1 : (int)child;
}

/* ================================================================
 *  Render shutdown context dict as scannable log line
 *  Port of Python format_context_for_log()
 * ================================================================ */

/* PoP: forensics_format_context @ gateway/shutdown_forensics.py:format_context_for_log */

char *forensics_format_context(json_node_t *ctx) {
    if (!ctx) return strdup("(null context)");

    const char *sig = json_object_get_string(ctx, "signal", "?");
    json_node_t *parent = json_object_get(ctx, "parent");
    const char *parent_cmd = parent ? json_object_get_string(parent, "cmdline", "(unknown)") : "(unknown)";
    const char *parent_name = parent ? json_object_get_string(parent, "name", "?") : "?";
    json_node_t *parent_pid_node = parent ? json_object_get(parent, "pid") : NULL;
    bool under_systemd = json_get_bool(ctx, "under_systemd", false);
    double loadavg = json_object_get_number(ctx, "loadavg_1m", -1.0);
    bool takeover = json_object_get_bool(ctx, "takeover_marker_for_self", false);
    bool planned_stop = json_has(ctx, "planned_stop_marker");

    /* Determine parent pid */
    int ppid_val = 0;
    if (parent_pid_node && parent_pid_node->type == JSON_NUMBER) {
        double dv = parent_pid_node->num_val;
        ppid_val = (int)dv;
    }

    char buf[2048];
    int n = snprintf(buf, sizeof(buf),
        "signal=%s under_systemd=%s parent_pid=%d parent_name=%s loadavg_1m=%.2f",
        sig ? sig : "?",
        under_systemd ? "yes" : "no",
        ppid_val,
        parent_name ? parent_name : "?",
        loadavg);

    if (takeover) {
        n += snprintf(buf + n, sizeof(buf) - (size_t)n,
                      " takeover_marker_present=self");
    }
    if (planned_stop) {
        n += snprintf(buf + n, sizeof(buf) - (size_t)n,
                      " planned_stop_marker_present=yes");
    }

    int tracer_pid = (int)json_object_get_number(ctx, "tracer_pid", 0);
    if (tracer_pid > 0) {
        n += snprintf(buf + n, sizeof(buf) - (size_t)n,
                      " tracer_pid=%d", tracer_pid);
    }

    snprintf(buf + n, sizeof(buf) - (size_t)n,
             " parent_cmdline=%s",
             parent_cmd ? parent_cmd : "");

    return strdup(buf);
}

/* ================================================================
 *  JSON-serialise context dict for structured ingestion
 *  Port of Python context_as_json()
 * ================================================================ */

/* PoP: forensics_context_to_json @ gateway/shutdown_forensics.py:context_as_json */

char *forensics_context_to_json(json_node_t *ctx) {
    if (!ctx) return strdup("{}");

    char *json_str = json_serialize(ctx);
    if (!json_str) return strdup("{}");
    return json_str;
}

/* ================================================================
 *  Parse systemd duration string to microseconds
 *  Port of Python _parse_systemd_duration_to_us()
 * ================================================================ */

/* PoP: forensics_parse_systemd_duration_us @ gateway/shutdown_forensics.py:parse_systemd_duration_to_us */
long forensics_parse_systemd_duration_us(const char *raw) {
    if (!raw || !*raw) return 0;

    struct {
        const char *suffix;
        long multiplier;
    } units[] = {
        {"us",  1},
        {"ms",  1000},
        {"s",   1000000},
        {"sec", 1000000},
        {"min", 60000000},
        {"h",   3600000000L},
        {"hr",  3600000000L},
        {NULL,  0}
    };

    long total_us = 0;
    const char *p = raw;
    char digits[64];
    char token[32];

    while (*p) {
        /* Skip whitespace */
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;

        /* Read digits */
        int di = 0;
        int has_dot = 0;
        while ((*p >= '0' && *p <= '9') || (*p == '.' && !has_dot)) {
            if (*p == '.') has_dot = 1;
            if (di < (int)sizeof(digits) - 1) digits[di++] = *p;
            p++;
        }
        digits[di] = '\0';

        if (di == 0) {
            /* No digits, skip the character */
            p++;
            continue;
        }

        /* Read alpha token */
        int ti = 0;
        while ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) {
            if (ti < (int)sizeof(token) - 1) token[ti++] = *p;
            p++;
        }
        token[ti] = '\0';

        /* Look up multiplier */
        long mult = 1000000; /* Default: seconds */
        for (int u = 0; units[u].suffix; u++) {
            if (strcasecmp(token, units[u].suffix) == 0) {
                mult = units[u].multiplier;
                break;
            }
        }

        /* If no token read, bare number = seconds */
        if (ti == 0) mult = 1000000;

        double val = atof(digits);
        total_us += (long)(val * mult);
    }

    return total_us > 0 ? total_us : 0;
}

/* ================================================================
 *  Check systemd TimeoutStopSec >= drain_timeout
 *  Port of Python check_systemd_timing_alignment()
 * ================================================================ */

/* Forward declaration */
long forensics_parse_systemd_duration_us(const char *raw);

/* PoP: forensics_check_systemd_timing @ gateway/shutdown_forensics.py:check_systemd_timing_alignment */
json_node_t *forensics_check_systemd_timing(double drain_timeout) {
    const char *invocation_id = getenv("INVOCATION_ID");
    if (!invocation_id) return NULL;

    /* Try to identify unit name from /proc/self/cgroup */
    char unit_name[256] = {0};
    FILE *cg = fopen("/proc/self/cgroup", "r");
    if (cg) {
        char line[512];
        while (fgets(line, sizeof(line), cg)) {
            if (strstr(line, ".service")) {
                char *last_slash = strrchr(line, '/');
                if (last_slash) {
                    char *dot = strstr(last_slash, ".service");
                    if (dot) {
                        size_t len = (size_t)(dot - last_slash + 8);
                        if (len < sizeof(unit_name)) {
                            memcpy(unit_name, last_slash + 1, len - 1);
                            unit_name[len - 1] = '\0';
                        }
                    }
                }
            }
        }
        fclose(cg);
    }

    if (!unit_name[0]) return NULL;

    /* Query systemctl TimeoutStopUSec */
    char cmd[512];
    snprintf(cmd, sizeof(cmd),
             "systemctl --user show '%s' --property=TimeoutStopUSec 2>/dev/null || "
             "systemctl show '%s' --property=TimeoutStopUSec 2>/dev/null",
             unit_name, unit_name);

    FILE *fp = popen(cmd, "r");
    if (!fp) return NULL;

    long timeout_us = 0;
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "TimeoutStopUSec=", 16) == 0) {
            const char *value = line + 16;
            /* Trim newline */
            size_t vlen = strlen(value);
            while (vlen > 0 && (value[vlen-1] == '\n' || value[vlen-1] == '\r')) vlen--;

            if (vlen > 0) {
                char valcopy[128];
                memcpy(valcopy, value, vlen);
                valcopy[vlen] = '\0';

                /* Try numeric microseconds first */
                char *end = NULL;
                long num = strtol(valcopy, &end, 10);
                if (end && *end == '\0' && num > 0) {
                    timeout_us = num;
                } else {
                    timeout_us = forensics_parse_systemd_duration_us(valcopy);
                }
            }
            break;
        }
    }
    pclose(fp);

    if (timeout_us <= 0) return NULL;

    double timeout_stop_sec = (double)timeout_us / 1000000.0;
    double headroom = 30.0;
    double expected = drain_timeout + headroom;

    json_node_t *result = json_new_object();
    if (!result) return NULL;

    json_object_set(result, "unit", json_new_string(unit_name));
    json_object_set(result, "timeout_stop_sec", json_new_number(timeout_stop_sec));
    json_object_set(result, "drain_timeout", json_new_number(drain_timeout));
    json_object_set(result, "expected_min", json_new_number(expected));
    json_object_set(result, "mismatch", json_new_bool(timeout_stop_sec < expected));

    return result;
}

/* ── Fixture-shaped shutdown-forensics ports ───────────────────────── */

static void sf_dump_sorted(char **out, size_t *len, size_t *cap, const json_t *v, char *tmpnum);
static void sf_dump_str_into(char **out, size_t *len, size_t *cap, const char *s) {
    char *j = json_dumps_default(json_string(s ? s : ""));
    /* leak-free enough for fixture rendering: rebuild via dumps of temp */
    size_t jl = strlen(j);
    if (*len + jl + 1 > *cap) { *cap = (*len + jl + 1) * 2 + 64; *out = (char *)realloc(*out, *cap); }
    memcpy(*out + *len, j, jl);
    *len += jl;
    (*out)[*len] = '\0';
}
static void sf_dump_sorted(char **out, size_t *len, size_t *cap, const json_t *v, char *tmpnum) {
    (void)tmpnum;
    if (!v || v->type == JSON_NULL) {
        const char *s = "null";
        size_t l = 4;
        if (*len + l + 1 > *cap) { *cap = (*len + l + 1) * 2 + 64; *out = (char *)realloc(*out, *cap); }
        memcpy(*out + *len, s, l); *len += l; (*out)[*len] = '\0';
        return;
    }
    if (v->type == JSON_BOOL) {
        const char *s = v->bool_val ? "true" : "false";
        size_t l = strlen(s);
        if (*len + l + 1 > *cap) { *cap = (*len + l + 1) * 2 + 64; *out = (char *)realloc(*out, *cap); }
        memcpy(*out + *len, s, l); *len += l; (*out)[*len] = '\0';
        return;
    }
    if (v->type == JSON_NUMBER) {
        char tmp[64];
        double x = v->num_val;
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18)
            snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
        else {
            int prec;
            for (prec = 15; prec <= 17; prec++) {
                snprintf(tmp, sizeof(tmp), "%.*g", prec, x);
                if (strtod(tmp, NULL) == x) break;
            }
        }
        size_t l = strlen(tmp);
        if (*len + l + 1 > *cap) { *cap = (*len + l + 1) * 2 + 64; *out = (char *)realloc(*out, *cap); }
        memcpy(*out + *len, tmp, l); *len += l; (*out)[*len] = '\0';
        return;
    }
    if (v->type == JSON_STRING) { sf_dump_str_into(out, len, cap, v->str_val); return; }
    if (v->type == JSON_ARRAY) {
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *out = (char *)realloc(*out, *cap); }
        (*out)[(*len)++] = '['; (*out)[*len] = '\0';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) {
                if (*len + 3 > *cap) { *cap = (*len + 3) * 2 + 64; *out = (char *)realloc(*out, *cap); }
                memcpy(*out + *len, ", ", 2); *len += 2; (*out)[*len] = '\0';
            }
            sf_dump_sorted(out, len, cap, v->c.items[i], tmpnum);
        }
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *out = (char *)realloc(*out, *cap); }
        (*out)[(*len)++] = ']'; (*out)[*len] = '\0';
        return;
    }
    if (v->type == JSON_OBJECT) {
        size_t n = v->c.count;
        size_t idxs[128];
        size_t nn = n < 128 ? n : 128;
        for (size_t i = 0; i < nn; i++) idxs[i] = i;
        for (size_t i = 0; i < nn; i++)
            for (size_t j = i + 1; j < nn; j++)
                if (strcmp(v->c.keys[idxs[j]] ? v->c.keys[idxs[j]] : "",
                           v->c.keys[idxs[i]] ? v->c.keys[idxs[i]] : "") < 0) {
                    size_t t = idxs[i]; idxs[i] = idxs[j]; idxs[j] = t;
                }
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *out = (char *)realloc(*out, *cap); }
        (*out)[(*len)++] = '{'; (*out)[*len] = '\0';
        for (size_t i = 0; i < nn; i++) {
            if (i) {
                if (*len + 3 > *cap) { *cap = (*len + 3) * 2 + 64; *out = (char *)realloc(*out, *cap); }
                memcpy(*out + *len, ", ", 2); *len += 2; (*out)[*len] = '\0';
            }
            sf_dump_str_into(out, len, cap, v->c.keys[idxs[i]]);
            if (*len + 3 > *cap) { *cap = (*len + 3) * 2 + 64; *out = (char *)realloc(*out, *cap); }
            memcpy(*out + *len, ": ", 2); *len += 2; (*out)[*len] = '\0';
            sf_dump_sorted(out, len, cap, v->c.items[idxs[i]], tmpnum);
        }
        if (*len + 2 > *cap) { *cap = (*len + 2) * 2 + 64; *out = (char *)realloc(*out, *cap); }
        (*out)[(*len)++] = '}'; (*out)[*len] = '\0';
        return;
    }
}

/* PoP: sf_context_as_json_json @ gateway/shutdown_forensics.py:context_as_json */
/* fx = {"ctx": {...}} */
char *sf_context_as_json_json(const json_t *fx) {
    const json_t *ctx = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "ctx") : NULL;
    if (!ctx || ctx->type != JSON_OBJECT) return strdup("{}");
    char *out = NULL;
    size_t len = 0, cap = 0;
    char tmpnum[64];
    sf_dump_sorted(&out, &len, &cap, ctx, tmpnum);
    return out ? out : strdup("{}");
}

/* PoP: sf_parse_systemd_us_json @ gateway/shutdown_forensics.py:parse_systemd_duration_to_us */
/* fx = {"raw": str|null} -> int render or "null" */
static bool sf_unit_mult(const char *token, size_t toklen, double *mult) {
    static const struct { const char *u; double m; } UNITS[] = {
        {"us", 1}, {"ms", 1000}, {"s", 1000000}, {"sec", 1000000},
        {"min", 60000000}, {"h", 3600000000.0}, {"hr", 3600000000.0},
        {"d", 86400000000.0}, {"w", 604800000000.0},
        {"month", 2629800000000.0}, {"y", 31557600000000.0}, {NULL, 0}};
    if (toklen == 0) { *mult = 1000000; return true; }
    char low[64];
    size_t pos = 0;
    for (size_t i = 0; i < toklen && pos + 1 < sizeof(low); i++) {
        unsigned char c = (unsigned char)token[i];
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[pos] = '\0';
    for (int i = 0; UNITS[i].u; i++)
        if (strcmp(low, UNITS[i].u) == 0) { *mult = UNITS[i].m; return true; }
    return false;
}
static bool sf_flush_pair(char *digits, size_t diglen, const char *token, size_t toklen, double *total) {
    double mult = 0;
    if (!sf_unit_mult(token, toklen, &mult)) return false;
    if (diglen == 0) return false;
    digits[diglen] = '\0';
    char *ep = NULL;
    double dv = strtod(digits, &ep);
    if (!ep || *ep != '\0') return false;
    *total += (double)(long long)(dv * mult);
    return true;
}

char *sf_parse_systemd_us_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    if (!*raw) return strdup("null");
    double total = 0;
    char token[64];
    char digits[128];
    size_t toklen = 0, diglen = 0;
    token[0] = '\0';
    digits[0] = '\0';
    bool failed = false;
    size_t total_len = strlen(raw);
    for (size_t idx = 0; idx <= total_len && !failed; idx++) {
        char ch = idx < total_len ? raw[idx] : ' ';
        bool is_digit = (ch >= '0' && ch <= '9') || ch == '.';
        bool is_alpha = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
        if (is_digit) {
            if (toklen > 0) {
                if (!sf_flush_pair(digits, diglen, token, toklen, &total)) { failed = true; break; }
                toklen = 0; diglen = 0;
                token[0] = '\0'; digits[0] = '\0';
            }
            if (diglen + 1 < sizeof(digits)) digits[diglen++] = ch;
            digits[diglen] = '\0';
        } else if (is_alpha) {
            if (toklen + 1 < sizeof(token)) token[toklen++] = ch;
            token[toklen] = '\0';
        } else {
            if (diglen > 0) {
                if (!sf_flush_pair(digits, diglen, token, toklen, &total)) { failed = true; break; }
                diglen = 0; toklen = 0;
                digits[0] = '\0'; token[0] = '\0';
            }
        }
    }
    if (failed || total <= 0) return strdup("null");
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "%lld", (long long)total);
    return strdup(tmp);
}

