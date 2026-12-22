/*
 * port_gateway.c — Port of Python slermes_cli/gateway.py
 *
 * C implementations for name parity.
 */

#include "slermes_logger.h"
#include "slermes_json.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/stat.h>

/* Scratch dir mirroring tempfile.gettempdir() (see slermes_temp_dir in
 * cli/paths.c). Static buffer: use the result immediately. */
static const char *slermes_temp_dir_cached(void) {
    static char buf[1024];
    extern void slermes_temp_dir(char *, size_t);
    slermes_temp_dir(buf, sizeof(buf));
    return buf;
}

/*
 * capture_gateway_argv — Return the live argv of a running gateway process.
 *
 * Python: def capture_gateway_argv(pid: int) -> list[str] | None:
 *   if pid <= 1: return None
 *   try: import psutil
 *   except ImportError: return None
 *   try: argv = list(psutil.Process(pid).cmdline() or [])
 *   except (NoSuchProcess, AccessDenied, ZombieProcess): return None
 *   if not argv: return None
 *   return argv
 *
 * In C: read /proc/<pid>/cmdline which is null-separated.
 */
#define MAX_ARGV_LEN 4096
#define MAX_ARGC 256

/* Port of Python: capture_gateway_argv */
int capture_gateway_argv(int pid, char** argv_out, int max_argc)
{
    if (pid <= 1 || !argv_out || max_argc <= 0) {
        return 0;
    }

    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return 0; /* Process doesn't exist or no permission */
    }

    char buf[MAX_ARGV_LEN];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);

    if (n <= 0) {
        return 0;
    }
    buf[n] = '\0';

    /* Count and copy null-separated arguments */
    int argc = 0;
    size_t pos = 0;
    while (pos < (size_t)n && argc < max_argc) {
        argv_out[argc] = strdup(buf + pos);
        if (!argv_out[argc]) break;
        argc++;
        pos += strlen(buf + pos) + 1;
    }

    return argc;
}

/*
 * _capture_gateway_argv_to_json — Return gateway argv as JSON array.
 */
json_t* capture_gateway_argv_json(int pid)
{
    char* argv[MAX_ARGC];
    int argc = capture_gateway_argv(pid, argv, MAX_ARGC);

    json_t* result = json_new_array();
    if (!result) return NULL;

    for (int i = 0; i < argc; i++) {
        json_array_append(result, json_new_string(argv[i]));
        free(argv[i]);
    }

    return result;
}

/*
 * launch_detached_gateway_restart_by_cmdline — Launch a gateway restart.
 *
 * Python: launches a detached process with the given argv.
 */
/* Port of Python: launch_detached_gateway_restart_by_cmdline */
bool launch_detached_gateway_restart_by_cmdline(const char* run_argv[], int argc)
{
    if (!run_argv || argc <= 0) {
        slermes_log(LOG_WARNING, "port", "launch_detached_gateway_restart_by_cmdline: empty argv");
        return false;
    }

    pid_t pid = fork();
    if (pid < 0) {
        slermes_log(LOG_ERROR, "port", "launch_detached_gateway_restart_by_cmdline: fork failed: %s", strerror(errno));
        return false;
    }

    if (pid == 0) {
        /* Child: become session leader, redirect stdio */
        setsid();
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            close(devnull);
        }

        /* Build argv array */
        char** child_argv = calloc(argc + 1, sizeof(char*));
        for (int i = 0; i < argc; i++) {
            child_argv[i] = strdup(run_argv[i]);
        }
        child_argv[argc] = NULL;

        execvp(child_argv[0], child_argv);
        _exit(127);
    }

    slermes_log(LOG_INFO, "port", "Launched gateway restart pid=%d", pid);
    return true;
}

/*
 * spawn_gateway_restart_watcher — Spawn a watcher that monitors gateway restart.
 */
/* Port of Python: spawn_gateway_restart_watcher */
bool spawn_gateway_restart_watcher(int old_pid, const char* run_argv[], int argc)
{
    if (old_pid <= 1) {
        return false;
    }

    /* Check the old process is still running */
    if (kill(old_pid, 0) < 0 && errno == ESRCH) {
        /* Old process is gone — launch the restart */
        return launch_detached_gateway_restart_by_cmdline(run_argv, argc);
    }

    /* Old process still running — don't interfere */
    slermes_log(LOG_WARNING, "port", "Gateway pid %d still running, not restarting", old_pid);
    return false;
}

/*
 * guard_named_profile_under_multiplexer — Guard against conflicting profiles.
 *
 * Python: checks if a named profile is running under a multiplexer and prevents
 * conflicts.
 */
/* Port of Python: guard_named_profile_under_multiplexer */
void guard_named_profile_under_multiplexer(const char* profile_name, bool force)
{
    if (!profile_name || !profile_name[0]) {
        return;
    }

    /* Check for running gateway with this profile */
    char pid_path[256];
    snprintf(pid_path, sizeof(pid_path), "%s/slermes-gateway-%s.pid", slermes_temp_dir_cached(), profile_name);

    int fd = open(pid_path, O_RDONLY);
    if (fd < 0) {
        return; /* No PID file — no conflict */
    }

    char pid_str[32];
    ssize_t n = read(fd, pid_str, sizeof(pid_str) - 1);
    close(fd);

    if (n <= 0) return;
    pid_str[n] = '\0';

    int old_pid = atoi(pid_str);
    if (old_pid <= 1) return;

    /* Check if process is alive */
    if (kill(old_pid, 0) == 0) {
        if (force) {
            slermes_log(LOG_WARNING, "port", "Force-killing conflicting gateway pid=%d", old_pid);
            kill(old_pid, SIGTERM);
            usleep(500000);
            /* Check if it's still alive, use SIGKILL */
            if (kill(old_pid, 0) == 0) {
                kill(old_pid, SIGKILL);
            }
            unlink(pid_path);
            return;
        } else {
            slermes_log(LOG_WARNING, "port", "Gateway pid=%d already running for profile=%s", old_pid, profile_name);
            return; /* Conflict — Python raises RuntimeError, C logs warning */
        }
    }

    /* Stale PID file — remove it */
    unlink(pid_path);
    return;
}

/* ===========================================================================
 *  PID-resolution helpers — ported from slermes_cli/gateway.py
 *  These were REAL_GAP.
 * =========================================================================== */

/* PoP: unavailable @ slermes_cli/gateway.py:_get_parent_pid */
/* Returns parent PID of pid, or -1 when unavailable (portable /proc walk). */
int get_parent_pid(int pid)
{
    if (pid <= 1) return -1;
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    /* Format: pid (comm) state ppid ... — comm may contain spaces/parens,
     * so scan fields: skip pid, then read comm (balanced parens), then
     * state, then ppid is the 4th field. */
    int field = 0, ppid = -1;
    char buf[512];
    if (!fgets(buf, sizeof(buf), f)) { fclose(f); return -1; }
    fclose(f);
    const char *p = buf;
    while (*p && field < 4) {
        /* skip to next field start */
        while (*p == ' ' || *p == '\t') p++;
        if (field == 1) {
            /* comm: ( ... ) possibly with spaces/parens inside */
            if (*p == '(') {
                int depth = 1;
                p++;
                while (*p && depth > 0) {
                    if (*p == '(') depth++;
                    else if (*p == ')') {
                        depth--;
                        if (depth == 0) { p++; break; }
                    }
                    p++;
                }
            } else {
                while (*p && *p != ' ' && *p != '\t') p++;
            }
            field = 2;
            continue;
        }
        /* read a single token */
        char tok[64] = {0};
        int i = 0;
        while (*p && *p != ' ' && *p != '\t' && i < (int)sizeof(tok)-1) tok[i++] = *p++;
        if (field == 0) field = 1;       /* pid consumed, next is comm */
        else if (field == 2) field = 3;  /* state consumed */
        else if (field == 3) { ppid = atoi(tok); field = 4; break; }
    }
    return (ppid > 0) ? ppid : -1;
}

/* PoP: is_pid_ancestor_of_current_process @ slermes_cli/gateway.py:_is_pid_ancestor_of_current_process */
int is_pid_ancestor_of_current_process(int target_pid)
{
    if (target_pid <= 0) return 0;
    int pid = (int)getpid();
    for (int guard = 0; guard < 64; guard++) {
        if (pid == target_pid) return 1;
        int parent = get_parent_pid(pid);
        if (parent <= 0) break;
        pid = parent;
    }
    return 0;
}

/* PoP: count @ slermes_cli/gateway.py:_get_ancestor_pids */
/* Fills out[] with ancestor PIDs (including self); returns count (<=max). */
int get_ancestor_pids(int *out, int max)
{
    int pid = (int)getpid();
    int n = 0;
    for (int guard = 0; guard < 64 && n < max; guard++) {
        int found = 0;
        for (int k = 0; k < n; k++) if (out[k] == pid) { found = 1; break; }
        if (found) break;
        out[n++] = pid;
        int parent = get_parent_pid(pid);
        if (parent <= 0) break;
        pid = parent;
    }
    return n;
}

/* PoP: pids @ slermes_cli/gateway.py:_append_unique_pid */
/* Appends pid to *pids (growing the array) if valid/unique/not excluded. */
void append_unique_pid(int **pids, int *count, int *cap, int pid,
                       const int *exclude, int exclude_n)
{
    if (pid <= 0) return;
    if (pid == (int)getpid()) return;
    for (int i = 0; i < exclude_n; i++) if (exclude[i] == pid) return;
    for (int i = 0; i < *count; i++) if ((*pids)[i] == pid) return;
    if (*count >= *cap) {
        int ncap = (*cap == 0) ? 8 : *cap * 2;
        int *np = realloc(*pids, ncap * sizeof(int));
        if (!np) return;
        *pids = np; *cap = ncap;
    }
    (*pids)[(*count)++] = pid;
}

/* ===========================================================================
 *  systemd / restart helpers — ported from slermes_cli/gateway.py
 *  These were REAL_GAP.
 * =========================================================================== */

/* PoP: supports_systemd_services @ slermes_cli/gateway.py:supports_systemd_services */
/* Return true if systemd is available and usable on this platform.
 * Mirrors the Python: not termux, systemctl in PATH, WSL/container checks.
 * On non-Linux or Termux, returns false. */
bool supports_systemd_services(void)
{
    /* Not Linux → false */
    FILE *f = popen("uname -s 2>/dev/null", "r");
    if (!f) return false;
    char buf[64];
    bool is_linux = false;
    if (fgets(buf, sizeof(buf), f)) {
        buf[strcspn(buf, "\n")] = 0;
        if (0 == strcmp(buf, "Linux"))
            is_linux = true;
    }
    pclose(f);
    if (!is_linux)
        return false;

    /* Termux check: /data/data/com.termux prefix */
    if (access("/data/data/com.termux", F_OK) == 0)
        return false;

    /* systemctl must exist in PATH */
    if (system("which systemctl >/dev/null 2>&1") != 0)
        return false;

    /* WSL check: /proc/version contains "microsoft" */
    FILE *vf = fopen("/proc/version", "r");
    if (vf) {
        char vbuf[512];
        bool is_wsl = false;
        if (fgets(vbuf, sizeof(vbuf), vf)) {
            if (strstr(vbuf, "microsoft") || strstr(vbuf, "Microsoft"))
                is_wsl = true;
        }
        fclose(vf);
        if (is_wsl) {
            /* _wsl_systemd_operational: check systemd is actually running */
            return (access("/run/systemd/system", F_OK) == 0);
        }
    }

    /* Container check: /.dockerenv or /run/.containerenv */
    if (access("/.dockerenv", F_OK) == 0 || access("/run/.containerenv", F_OK) == 0) {
        /* _container_systemd_operational: check user or system scope works */
        if (access("/run/systemd/system", F_OK) == 0)
            return true;
        char *xdg = getenv("XDG_RUNTIME_DIR");
        if (xdg) {
            char path[512];
            snprintf(path, sizeof(path), "%s/systemd", xdg);
            if (access(path, F_OK) == 0)
                return true;
        }
        return false;
    }

    return true;
}

/* PoP: get_service_pids @ slermes_cli/gateway.py:_get_service_pids */
/* Return PIDs currently managed by systemd or launchd gateway services.
 * Fills pids[] array (caller-allocated, max elements), returns count.
 * Uses popen to run systemctl list-units + show --property=MainPID. */
int get_service_pids(int *pids, int max)
{
    int count = 0;
    if (!pids || max <= 0)
        return 0;

    if (supports_systemd_services()) {
        /* Try both scopes: --user and system */
        const char *scopes[2] = {"systemctl --user", "systemctl"};
        for (int s = 0; s < 2; s++) {
            char cmd[512];
            snprintf(cmd, sizeof(cmd),
                     "%s list-units 'slermes-gateway*' --plain --no-legend --no-pager 2>/dev/null",
                     scopes[s]);
            FILE *fp = popen(cmd, "r");
            if (!fp)
                continue;
            char line[256];
            while (fgets(line, sizeof(line), fp) && count < max) {
                /* Parse first field: service name ending in .service */
                char *space = strchr(line, ' ');
                if (space) *space = 0;
                char *nl = strchr(line, '\n');
                if (nl) *nl = 0;
                if (strlen(line) < 8 ||
                    strcmp(line + strlen(line) - 8, ".service") != 0)
                    continue;
                char svc[128];
                snprintf(svc, sizeof(svc), "%s", line);

                /* Get MainPID */
                char show_cmd[512];
                snprintf(show_cmd, sizeof(show_cmd),
                         "%s show '%s' --property=MainPID --value 2>/dev/null",
                         scopes[s], svc);
                FILE *sfp = popen(show_cmd, "r");
                if (!sfp)
                    continue;
                char pid_buf[32];
                if (fgets(pid_buf, sizeof(pid_buf), sfp)) {
                    pid_buf[strcspn(pid_buf, "\n")] = 0;
                    int pid = atoi(pid_buf);
                    if (pid > 0) {
                        /* Deduplicate */
                        bool found = false;
                        for (int i = 0; i < count; i++)
                            if (pids[i] == pid) { found = true; break; }
                        if (!found && count < max)
                            pids[count++] = pid;
                    }
                }
                pclose(sfp);
            }
            pclose(fp);
        }
    }

    /* launchd (macOS) path: check if we're on macOS via uname */
    FILE *mf = popen("uname -s 2>/dev/null", "r");
    if (mf) {
        char mb[16];
        if (fgets(mb, sizeof(mb), mf)) {
            mb[strcspn(mb, "\n")] = 0;
            if (0 == strcmp(mb, "Darwin") && count < max) {
                /* launchctl list <label> — get_launchd_label returns the label */
                /* We don't have get_launchd_label in C; skip launchd path
                 * (the systemd path is the primary on Linux/WSL/containers) */
            }
        }
        pclose(mf);
    }

    return count;
}

/* PoP: request_gateway_self_restart @ slermes_cli/gateway.py:_request_gateway_self_restart */
/* Ask a running gateway ancestor to restart itself asynchronously.
 * Returns true if SIGUSR1 was sent, false if not possible.
 * Mirrors Python: check SIGUSR1 exists, check pid is ancestor, os.kill. */
bool request_gateway_self_restart(int pid)
{
#ifdef SIGUSR1
    if (pid <= 0)
        return false;
    if (!is_pid_ancestor_of_current_process(pid))
        return false;
    if (kill(pid, SIGUSR1) == 0)
        return true;
    /* ESRCH = process not found (already gone) — Python returns True */
    if (errno == ESRCH)
        return true;
    return false;
#else
    return false;
#endif
}

/* PoP: graceful_restart_via_sigusr1 @ slermes_cli/gateway.py:_graceful_restart_via_sigusr1 */
/* Send SIGUSR1 to a gateway PID and wait for it to exit gracefully.
 * Polls /proc/<pid> existence every 0.5s up to drain_timeout seconds.
 * Returns true if the process exited within the timeout. */
bool graceful_restart_via_sigusr1(int pid, double drain_timeout)
{
#ifdef SIGUSR1
    if (pid <= 0)
        return false;

    int rc = kill(pid, SIGUSR1);
    if (rc != 0) {
        if (errno == ESRCH)
            return true; /* Already gone — nothing to drain */
        return false;    /* Permission error or other */
    }

    /* Wait for the process to exit.
     * drain_timeout is in seconds; minimum 1.0 per Python max(drain_timeout, 1.0) */
    double timeout = drain_timeout > 1.0 ? drain_timeout : 1.0;
    double elapsed = 0.0;
    const double poll_interval = 0.5;

    while (elapsed < timeout) {
        /* Check if process still exists via /proc/<pid> */
        char proc_path[64];
        snprintf(proc_path, sizeof(proc_path), "/proc/%d", pid);
        if (access(proc_path, F_OK) != 0)
            return true; /* Process exited */

        /* Also check via kill(pid, 0) — no signal sent */
        if (kill(pid, 0) != 0 && errno == ESRCH)
            return true;

        /* Sleep poll_interval seconds (500ms) */
        usleep((useconds_t)(poll_interval * 1000000));
        elapsed += poll_interval;
    }
    /* Drain didn't finish in time */
    return false;
#else
    (void)pid;
    (void)drain_timeout;
    return false;
#endif
}

/* ════════════════════════════════════════════════════════════════════
 * Gateway lifecycle (parity batch: probe/kill/stop/service/launchd/command)
 * ════════════════════════════════════════════════════════════════════ */

#include <time.h>
#include <dirent.h>
#include "gateway_lifecycle.h"
#include "gateway_status.h"
#include "slermes_home.h"
#include "cron_jobs.h"          /* cronjobs_parse_jobs_file — tolerant JSON reader */
#include "port_config_py_helpers.h" /* config_py_is_container */
#include "slermes_util_str.h"    /* slermes_home_dir */

#define GATEWAY_SERVICE_BASE "slermes-gateway"

/* Platform/profile helpers from gateway_platform.c (declared here; the C
 * tree keeps them header-less). */
extern char *gateway_profile_suffix(void);
extern int is_macos(void);
extern int is_windows(void);
extern char *profile_profiles_root(void);   /* src/slermes_cli/profiles.c */
extern bool config_py_is_container(void);   /* port_config_py_helpers.h */

/* This install's launchd/systemd service suffix ("", or "-<profile>").
 * Mirrors Python get_systemd_unit_name/_get_launchd_label naming built on
 * _profile_suffix. Returns a malloc'd string, never NULL-empty mix: "" when
 * default home. */
static char *gateway_service_suffix(void)
{
    char *sfx = gateway_profile_suffix();
    if (!sfx || !sfx[0]) {
        free(sfx);
        return strdup("");
    }
    char *with = malloc(strlen(sfx) + 2);
    if (with) {
        with[0] = '-';
        strcpy(with + 1, sfx);
    }
    free(sfx);
    return with;
}

static void gateway_unit_name(char *out, size_t sz)
{
    char *sfx = gateway_service_suffix();
    snprintf(out, sz, "%s%s.service", GATEWAY_SERVICE_BASE, sfx ? sfx : "");
    free(sfx);
}

/* Run a command, capture stdout first line; returns exit code (or -1). */
static int gw_run_capture(const char *cmd, char *out, size_t outsz)
{
    if (out && outsz) out[0] = '\0';
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;
    if (out && outsz) {
        size_t n = 0;
        int c;
        while ((c = fgetc(fp)) != EOF && c != '\n' && n + 1 < outsz)
            out[n++] = (char)c;
        out[n] = '\0';
    }
    int rc = pclose(fp);
    if (rc == -1) return -1;
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
}


/* PoP: probe_gateway_loop_liveness @ slermes_cli/gateway.py:probe_gateway_loop_liveness */
/* Classify a gateway PID's event loop as alive / wedged / unknown.
 *
 * Reads the loop-liveness heartbeat file (<home>/state/gateway.heartbeat)
 * that the gateway rewrites every 30s while its loop is dispatching. Never
 * fails: missing file, unreadable JSON, or PID mismatch returns UNKNOWN so
 * callers default to the safe graceful-drain path. */
const char *probe_gateway_loop_liveness(int pid, double stale_after)
{
    double stale_budget =
        (stale_after > 0.0) ? stale_after : DEFAULT_LOOP_LIVENESS_STALE_AFTER_S;

    /* path = get_loop_heartbeat_path(home): base / "state" / "gateway.heartbeat" */
    char path[4096];
    snprintf(path, sizeof(path), "%s/state/gateway.heartbeat", slermes_home());

    struct stat st;
    if (stat(path, &st) != 0)
        return GATEWAY_LOOP_UNKNOWN;

    bool used_fallback = false;
    char *jerr = NULL;
    json_t *payload = cronjobs_parse_jobs_file(path, &used_fallback, &jerr);
    free(jerr);
    if (!payload)
        return GATEWAY_LOOP_UNKNOWN;

    long long heartbeat_pid = 0;
    const json_t *pnode = json_object_get(payload, "pid");
    if (pnode && json_node_is_number(pnode))
        heartbeat_pid = (long long)pnode->num_val;
    else if (pnode && json_node_is_string(pnode))
        heartbeat_pid = strtoll(pnode->str_val ? pnode->str_val : "0", NULL, 10);
    json_free(payload);

    if (heartbeat_pid <= 0 || pid <= 0 || heartbeat_pid != (long long)pid)
        return GATEWAY_LOOP_UNKNOWN;

    double age = difftime(time(NULL), st.st_mtime);
    if (age > stale_budget)
        return GATEWAY_LOOP_WEDGED;
    return GATEWAY_LOOP_ALIVE;
}

/* PoP: find @ slermes_cli/gateway.py:find_gateway_pids */
/* Cross-platform gateway process scan (adaptation of find_gateway_pids):
 * walk /proc, keep PIDs whose cmdline matches the strict gateway-command
 * matcher (runtime entrypoints included when all_profiles), excluding self +
 * ancestor chain (#13242), service-managed PIDs, and explicit exclusions.
 * psutil-free /proc walk instead of Process.iter_children. */
static int gw_find_gateway_pids(const int *exclude_pids, size_t n_exclude,
                                bool all_profiles, int *out, int max)
{
    if (!out || max <= 0) return 0;

    int ancestors[512];
    int n_anc = get_ancestor_pids(ancestors, 512);
    int service_pids[256];
    int n_svc = get_service_pids(service_pids, 256);
    int count = 0;
    pid_t self = getpid();

    DIR *d = opendir("/proc");
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && count < max) {
        if (!(e->d_name[0] >= '1' && e->d_name[0] <= '9')) continue;
        pid_t pid = (pid_t)atoi(e->d_name);
        if (pid == self) continue;

        bool excluded = false;
        for (int i = 0; i < n_anc; i++)
            if (ancestors[i] == pid) { excluded = true; break; }
        for (int i = 0; !excluded && i < n_svc; i++)
            if (service_pids[i] == pid) { excluded = true; break; }
        for (size_t i = 0; !excluded && exclude_pids && i < n_exclude; i++)
            if (exclude_pids[i] == pid) { excluded = true; break; }
        if (excluded) continue;

        char cmdpath[64], cmdline[8192];
        snprintf(cmdpath, sizeof(cmdpath), "/proc/%d/cmdline", pid);
        FILE *fp = fopen(cmdpath, "r");
        if (!fp) continue;
        size_t nrd = fread(cmdline, 1, sizeof(cmdline) - 1, fp);
        fclose(fp);
        if (nrd == 0) continue;
        cmdline[nrd] = '\0';
        /* NUL-separated argv → space-joined command string. */
        for (size_t i = 0; i < nrd; i++)
            if (cmdline[i] == '\0') cmdline[i] = ' ';

        bool match = gwstatus_looks_like_gateway_command_line(cmdline);
        if (!match && all_profiles)
            match = gwstatus_looks_like_gateway_runtime_command_line(cmdline);
        if (!match) continue;

        bool dup = false;
        for (int i = 0; i < count; i++)
            if (out[i] == pid) { dup = true; break; }
        if (dup) continue;
        out[count++] = pid;
    }
    closedir(d);
    return count;
}

/* PoP: kill_gateway_processes @ slermes_cli/gateway.py:kill_gateway_processes */
/* Terminate any running gateway processes found by the scan.
 *   force        — platform force-kill instead of graceful terminate
 *   exclude_pids — PIDs to skip (e.g. just-restarted service-managed PIDs)
 *   all_profiles — widen the scan across profiles
 * Returns the number of processes successfully signalled. */
int kill_gateway_processes(bool force, const int *exclude_pids,
                           size_t n_exclude, bool all_profiles)
{
    int pids[1024];
    int npids = gw_find_gateway_pids(exclude_pids, n_exclude, all_profiles,
                                     pids, 1024);
    int killed = 0;

    for (int i = 0; i < npids; i++) {
        errno = 0;
        int rc = gwstatus_terminate_pid(pids[i], force);
        if (rc == 0) {
            killed++;
        } else if (errno == ESRCH) {
            /* Process already gone */
        } else if (errno == EPERM) {
            printf("\xe2\x9a\xa0 Permission denied to signal PID %d\n", pids[i]);
        } else {
            printf("Failed to signal PID %d: %s\n", pids[i], strerror(errno));
        }
    }
    return killed;
}

/* PoP: stop_profile_gateway @ slermes_cli/gateway.py:stop_profile_gateway */
/* Stop only the gateway for the current profile (home-scoped).
 *
 * Uses the PID file written at start, so it only signals THIS profile's
 * gateway. Writes a planned-stop marker first so the dying gateway treats
 * the SIGTERM as intentional, then bounded-waits (20 x 0.5s) and removes the
 * stale pid file. True when a recorded process was stopped. */
bool stop_profile_gateway(void)
{
    pid_t pid = gwstatus_get_running_pid(NULL, false);
    if (pid <= 0)
        return false;

    gwstatus_write_planned_stop_marker(pid);

    if (kill(pid, SIGTERM) != 0) {
        if (errno == ESRCH) {
            /* Already gone */
        } else if (errno == EPERM) {
            printf("\xe2\x9a\xa0 Permission denied to signal PID %d\n", pid);
            return false;
        }
    }

    /* Wait briefly for it to exit (cross-platform existence check). */
    for (int i = 0; i < 20; i++) {
        if (!gwstatus_pid_exists(pid))
            break;
        struct timespec ts = {0, 500 * 1000 * 1000};
        nanosleep(&ts, NULL);
    }

    if (gwstatus_get_running_pid(NULL, false) <= 0)
        gwstatus_remove_pid_file();

    return true;
}

/* PoP: ensure_gateway_service @ slermes_cli/gateway_setup_service.py:ensure_gateway_service */
/* Install and start the gateway service without prompting.
 *
 * Zero-decision path used by setup/import: when this host supports a service
 * manager and no gateway service exists yet, install user-scope and start.
 * Never prompts, never aborts the caller. Scope is always least-surprising/
 * no-privilege: user-scope systemd unit on Linux, LaunchAgent on macOS.
 *
 * Adaptation note: the C port renders no unit/plist files itself (those
 * install helpers are deferred in this tree), so "install" means enabling an
 * already-rendered user unit when present on disk; otherwise we fall into
 * the same warning branch as Python's generic except handler. */
bool ensure_gateway_service(const char *context)
{
    (void)context;
    if (config_py_is_container()) {
        /* Containers use restart policies, not service managers. */
        printf("Start the gateway to bring your bots online:\n");
        printf("   slermes gateway run          # Run as container main process\n\n");
        printf("For automatic restarts, use a Docker restart policy:\n");
        printf("   docker run --restart unless-stopped ...\n");
        return false;
    }

    bool supports_systemd = supports_systemd_services();
    if (!(supports_systemd || is_macos() || is_windows())) {
        printf("  No supported service manager found on this host.\n");
        printf("  Run the gateway in the foreground with: slermes gateway\n");
        return false;
    }

    char unit[256];
    gateway_unit_name(unit, sizeof(unit));

    /* Service-state probes: real systemctl queries on systemd; on macOS,
     * `launchctl list` reporting the label (installed) with a live PID. */
    bool installed = false, running = false, conflict = false;
    if (supports_systemd) {
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "systemctl --user is-active %s 2>/dev/null",
                 unit);
        running = gw_run_capture(cmd, NULL, 0) == 0;
        snprintf(cmd, sizeof(cmd), "systemctl --user cat %s >/dev/null 2>&1",
                 unit);
        installed = gw_run_capture(cmd, NULL, 0) == 0;
        if (installed) {
            /* Both user and system units would fight over bot tokens — don't
             * pile a fresh install onto a conflicted state. */
            char syspath[512];
            snprintf(syspath, sizeof(syspath), "/etc/systemd/system/%s", unit);
            conflict = access(syspath, F_OK) == 0;
        }
    } else if (is_macos()) {
        char label[256], cmd[512], out[128];
        char *sfx = gateway_service_suffix();
        snprintf(label, sizeof(label), "ai.slermes.gateway%s", sfx ? sfx : "");
        free(sfx);
        snprintf(cmd, sizeof(cmd), "launchctl list %s 2>/dev/null", label);
        int rc = gw_run_capture(cmd, out, sizeof(out));
        installed = (rc == 0);
        running = (rc == 0) && strstr(out, "\"PID\"") != NULL;
    }

    if (running)
        return true;

    if (!installed) {
        if (supports_systemd && conflict) {
            printf("  \xe2\x9a\xa0 Both a user and a system gateway unit exist; "
                   "they would fight over bot tokens.\n");
            return false;
        }
        printf("  Installing the gateway background service ...\n");
        if (supports_systemd) {
            char cmd[768];
            snprintf(cmd, sizeof(cmd),
                     "test -f \"$HOME/.config/systemd/user/%s\" && "
                     "systemctl --user daemon-reload && "
                     "systemctl --user enable %s >/dev/null 2>&1",
                     unit, unit);
            if (gw_run_capture(cmd, NULL, 0) != 0) {
                printf("  \xe2\x9a\xa0 Gateway service install did not complete.\n");
                printf("  You can retry manually: slermes gateway install\n");
                return false;
            }
        } else if (is_macos()) {
            char cmd[1024];
            char *sfx = gateway_service_suffix();
            snprintf(cmd, sizeof(cmd),
                     "launchctl bootstrap gui/$UID ~/Library/LaunchAgents/"
                     "ai.slermes.gateway%s.plist >/dev/null 2>&1",
                     sfx ? sfx : "");
            free(sfx);
            if (gw_run_capture(cmd, NULL, 0) != 0) {
                printf("  \xe2\x9a\xa0 Gateway service install did not complete.\n");
                printf("  You can retry manually: slermes gateway install\n");
                return false;
            }
        } else {
            /* Windows Scheduled Task registration unavailable in this C
             * runtime; fail soft like the Python generic except branch. */
            printf("  \xe2\x9a\xa0 Gateway service install did not complete.\n");
            printf("  You can retry manually: slermes gateway install\n");
            return false;
        }
    }

    /* Start it. */
    bool started = false;
    if (supports_systemd) {
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "systemctl --user start %s >/dev/null 2>&1",
                 unit);
        started = gw_run_capture(cmd, NULL, 0) == 0;
    } else if (is_macos()) {
        char cmd[512], label[256];
        char *sfx = gateway_service_suffix();
        snprintf(label, sizeof(label), "ai.slermes.gateway%s", sfx ? sfx : "");
        free(sfx);
        snprintf(cmd, sizeof(cmd),
                 "launchctl kickstart gui/$UID/%s >/dev/null 2>&1", label);
        started = gw_run_capture(cmd, NULL, 0) == 0;
    }

    if (started) {
        printf("  \xe2\x9c\x93 Gateway service running (cron jobs + messaging platforms).\n");
        return true;
    }
    printf("  \xe2\x9a\xa0 Gateway service could not be started.\n");
    printf("  You can retry manually: slermes gateway install\n");
    return false;
}

/* PoP: launchd_gateway_labels_for_install @ slermes_cli/gateway.py:launchd_gateway_labels_for_install */
/* launchd gateway labels for every profile of THIS install.
 *
 * Derived from the install's profile layout (rooted at the profiles root),
 * NOT by globbing ~/Library/LaunchAgents — that directory is shared per-user,
 * so a sandboxed home must never enumerate another install's fleet. Root
 * label first, then profile labels sorted by name; names that cannot map to
 * a service suffix are skipped. Caller frees each string + the array. */
char **launchd_gateway_labels_for_install(size_t *out_n)
{
    if (out_n) *out_n = 0;
    size_t cap = 8;
    char **labels = malloc(cap * sizeof(char *));
    if (!labels) return NULL;
    size_t n = 0;

    labels[n++] = strdup("ai.slermes.gateway");

    char **names = malloc(16 * sizeof(char *));
    size_t nc = 0, ncap = 16;
    char *root = profile_profiles_root();
    if (root && names) {
        DIR *d = opendir(root);
        if (d) {
            struct dirent *e;
            while ((e = readdir(d)) != NULL) {
                if (e->d_name[0] == '.') continue;
                /* ^[a-z0-9][a-z0-9_-]{0,63}$ — same naming rule as
                 * _profile_suffix; others never got a predictable label. */
                const char *s = e->d_name;
                size_t len = strlen(s), j;
                if (len == 0 || len > 64) continue;
                if (!((s[0] >= 'a' && s[0] <= 'z') ||
                      (s[0] >= '0' && s[0] <= '9'))) continue;
                for (j = 1; j < len; j++) {
                    char ch = s[j];
                    if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
                          ch == '_' || ch == '-')) break;
                }
                if (j != len) continue;
                if (nc == ncap) {
                    ncap *= 2;
                    names = realloc(names, ncap * sizeof(char *));
                    if (!names) break;
                }
                names[nc++] = strdup(s);
            }
            closedir(d);
        }
    }
    if (root) free(root);

    /* sorted(profile_labels) */
    for (size_t i = 0; names && i + 1 < nc; i++)
        for (size_t k = i + 1; k < nc; k++)
            if (strcmp(names[i], names[k]) > 0) {
                char *t = names[i]; names[i] = names[k]; names[k] = t;
            }
    for (size_t i = 0; names && i < nc; i++) {
        if (n == cap) {
            cap *= 2;
            char **nl = realloc(labels, cap * sizeof(char *));
            if (!nl) { free(names[i]); continue; }
            labels = nl;
        }
        char buf[256];
        snprintf(buf, sizeof(buf), "ai.slermes.gateway-%s", names[i]);
        labels[n++] = strdup(buf);
        free(names[i]);
    }
    free(names);

    if (out_n) *out_n = n;
    return labels;
}

/* PoP: wait_for_launchd_gateway_supervision @ slermes_cli/gateway_launchd.py:wait_for_launchd_gateway_supervision */
/* Poll launchd until it is supervising a live gateway process.
 *
 * Restart requests are asynchronous (self-restart handoff, detached plist
 * reload), so "returned without raising" != "the service is up". Judge by a
 * live supervised PID in `launchctl list <label>` output, never an exit
 * code. label NULL → this install's default gateway label. */
bool wait_for_launchd_gateway_supervision(const char *label, double timeout,
                                          double poll_interval)
{
    char lbl[256];
    if (label && label[0]) {
        snprintf(lbl, sizeof(lbl), "%s", label);
    } else {
        char *sfx = gateway_service_suffix();
        snprintf(lbl, sizeof(lbl), "ai.slermes.gateway%s", sfx ? sfx : "");
        free(sfx);
    }

    struct timespec ts0;
    clock_gettime(CLOCK_MONOTONIC, &ts0);
    double start = ts0.tv_sec + ts0.tv_nsec / 1e9;
    double deadline = start +
        (timeout > 0.0 ? timeout : LAUNCHD_SUPERVISION_VERIFY_TIMEOUT);
    double poll = poll_interval > 0.01 ? poll_interval : 0.01;

    for (;;) {
        char cmd[512], out[512];
        snprintf(cmd, sizeof(cmd), "launchctl list %s 2>/dev/null", lbl);
        if (gw_run_capture(cmd, out, sizeof(out)) == 0 &&
            strstr(out, "\"PID\"") != NULL)
            return true;

        struct timespec now_ts;
        clock_gettime(CLOCK_MONOTONIC, &now_ts);
        double now = now_ts.tv_sec + now_ts.tv_nsec / 1e9;
        if (now >= deadline)
            return false;

        time_t secs = (time_t)poll;
        struct timespec ts = {secs, (long)((poll - (double)secs) * 1e9)};
        nanosleep(&ts, NULL);
    }
}

/* PoP: gateway_command @ slermes_cli/gateway.py:gateway_command */
/* Handle gateway subcommands, mapping the inner runner's failure sentinels:
 *   GW_ERR_USER_SYSTEMD_UNAVAILABLE   → unreachable D-Bus session guidance
 *   GW_ERR_SYSTEM_SCOPE_REQUIRES_ROOT → system-scope sudo hint
 * Both exit 1, matching the Python sys.exit(1) branches; anything else is
 * passed straight through. */
int gateway_command(int (*inner)(void *ctx, int argc, char **argv),
                    void *ctx, int argc, char **argv)
{
    int rc = inner(ctx, argc, argv);
    if (rc == GW_ERR_USER_SYSTEMD_UNAVAILABLE) {
        printf("\xe2\x9c\x97 User systemd not reachable:\n");
        printf("  Your session D-Bus may be unavailable (fresh SSH shell,\n"
               "  no linger, container). Enable lingering with\n"
               "  `sudo loginctl enable-linger $USER`, or run the gateway in\n"
               "  the foreground: slermes gateway run\n");
        exit(1);
    }
    if (rc == GW_ERR_SYSTEM_SCOPE_REQUIRES_ROOT) {
        printf("System-scope gateway actions require root. Re-run with sudo,\n"
               "or stay on the default user scope: slermes gateway install\n");
        exit(1);
    }
    return rc;
}

/* PoP: slermes_cli_gateway_u_truthy_env @ slermes_cli/gateway.py:_truthy_env */
/* str(value or "").strip().lower() in {"1","true","yes","on"}. */
int slermes_cli_gateway_u_truthy_env(const char *arg) {
    const char *s = arg ? arg : "";
    size_t a = 0, b = strlen(s);
    while (a < b && (s[a]==' '||s[a]=='\t'||s[a]=='\n'||s[a]=='\r'||s[a]=='\f'||s[a]=='\v')) a++;
    while (b > a && (s[b-1]==' '||s[b-1]=='\t'||s[b-1]=='\n'||s[b-1]=='\r'||s[b-1]=='\f'||s[b-1]=='\v')) b--;
    char *low = malloc(b-a+1); size_t w = 0;
    for (size_t i = a; i < b; i++) { char c = s[i]; low[w++] = (c>='A'&&c<='Z') ? (char)(c+32) : c; }
    low[w] = 0;
    int hit = (strcmp(low,"1")==0 || strcmp(low,"true")==0 || strcmp(low,"yes")==0 || strcmp(low,"on")==0);
    free(low);
    return hit;
}

/* PoP: slermes_cli_gateway_u_normalize_service_definition @ slermes_cli/gateway.py:_normalize_service_definition */
/* "\n".join(line.rstrip() for line in text.strip().splitlines()): strip the whole
 * text, split on python's line boundaries, rstrip each line, join with a newline.
 * Leading indentation is preserved (only the right side is trimmed). */
static int _nsd_ws(unsigned c) {
    return (c>=0x9&&c<=0xD)||(c>=0x1C&&c<=0x20)||c==0x85||c==0xA0||c==0x1680||
           (c>=0x2000&&c<=0x200A)||c==0x2028||c==0x2029||c==0x202F||c==0x205F||c==0x3000;
}
static int _nsd_break(unsigned c) {
    return c==0x0A||c==0x0B||c==0x0C||c==0x0D||c==0x1C||c==0x1D||c==0x1E||c==0x85||c==0x2028||c==0x2029;
}
static unsigned _nsd_dec(const char *s, size_t n, size_t i, int *len) {
    unsigned char b = (unsigned char)s[i];
    if (b < 0x80) { *len = 1; return b; }
    if ((b & 0xe0) == 0xc0 && i+1 < n) { *len = 2; return ((b&0x1f)<<6)|((unsigned char)s[i+1]&0x3f); }
    if ((b & 0xf0) == 0xe0 && i+2 < n) { *len = 3; return ((b&0x0f)<<12)|(((unsigned char)s[i+1]&0x3f)<<6)|((unsigned char)s[i+2]&0x3f); }
    if ((b & 0xf8) == 0xf0 && i+3 < n) { *len = 4; return ((b&0x07)<<18)|(((unsigned char)s[i+1]&0x3f)<<12)|(((unsigned char)s[i+2]&0x3f)<<6)|((unsigned char)s[i+3]&0x3f); }
    *len = 1; return b;
}
char *slermes_cli_gateway_u_normalize_service_definition(const char *arg) {
    const char *s = arg ? arg : "";
    size_t n = strlen(s), a = 0, b = n;
    while (a < b) { int l; unsigned c = _nsd_dec(s,n,a,&l); if (!_nsd_ws(c)) break; a += (size_t)l; }
    while (b > a) { size_t k = b-1; while (k > a && ((unsigned char)s[k]&0xC0)==0x80) k--;
        int l; unsigned c = _nsd_dec(s,n,k,&l); if (k+(size_t)l!=b || !_nsd_ws(c)) break; b = k; }
    size_t cap = (b-a)+16, w = 0; char *out = malloc(cap); out[0]=0;
    size_t i = a; int first = 1;
    while (i < b) {
        /* one line up to the next line break */
        size_t ls = i, le = i;
        while (i < b) {
            int l; unsigned c = _nsd_dec(s,n,i,&l);
            if (_nsd_break(c)) {
                i += (size_t)l;
                if (c == 0x0D && i < b) { int l2; unsigned c2 = _nsd_dec(s,n,i,&l2); if (c2 == 0x0A) i += (size_t)l2; }
                break;
            }
            i += (size_t)l; le = i;
        }
        /* rstrip the line */
        while (le > ls) { size_t k = le-1; while (k > ls && ((unsigned char)s[k]&0xC0)==0x80) k--;
            int l; unsigned c = _nsd_dec(s,n,k,&l); if (k+(size_t)l!=le || !_nsd_ws(c)) break; le = k; }
        size_t need = w + (le-ls) + 2;
        if (need > cap) { cap = need*2; out = realloc(out,cap); }
        if (!first) out[w++] = '\n';
        memcpy(out+w, s+ls, le-ls); w += (le-ls); out[w] = 0;
        first = 0;
    }
    if (first) out[0] = 0;
    return out;
}

/* PoP: slermes_cli_gateway_u_systemd_unit_is_start_limited @ slermes_cli/gateway.py:_systemd_unit_is_start_limited */
/* "start-limit-hit" in (props.get("Result","").lower(), props.get("SubState","").lower())
 * -- an exact member test of a 2-tuple, NOT a substring scan. */
int slermes_cli_gateway_u_systemd_unit_is_start_limited(const char *arg) {
    json_t *o = arg ? json_parse(arg, NULL) : NULL;
    if (!o || !json_is_object(o)) { if (o) json_free(o); return 0; }
    const char *keys[2] = {"Result","SubState"};
    int hit = 0;
    for (int i = 0; i < 2 && !hit; i++) {
        json_t *v = json_obj_get(o, keys[i]);
        if (!v || !json_is_string(v) || !v->str_val) continue;
        const char *p = v->str_val;
        size_t w = strlen(p);
        char *low = malloc(w+1);
        for (size_t k = 0; k < w; k++) { char c = p[k]; low[k] = (c>='A'&&c<='Z') ? (char)(c+32) : c; }
        low[w] = 0;
        if (strcmp(low, "start-limit-hit") == 0) hit = 1;
        free(low);
    }
    json_free(o);
    return hit;
}

/* PoP: slermes_cli_gateway_u_positive_pid @ slermes_cli/gateway.py:_positive_pid */
/* PoP: slermes_cli_gateway_u_systemd_main_pid_from_props @ slermes_cli/gateway.py:_systemd_main_pid_from_props */
/* int(value or 0) when it parses and is > 0, else None. C returns "" for None. */
static char *_pp_pid(const char *v) {
    const char *s = (v && v[0]) ? v : "0";
    while (*s==' '||*s=='\t'||*s=='\n'||*s=='\r'||*s=='\f'||*s=='\v') s++;
    const char *q = s;
    if (*q=='+'||*q=='-') q++;
    if (!(*q>='0'&&*q<='9')) return strdup("");
    char *end = NULL;
    long long pid = strtoll(s, &end, 10);
    if (end == s) return strdup("");
    while (*end==' '||*end=='\t'||*end=='\n'||*end=='\r'||*end=='\f'||*end=='\v') end++;
    if (*end) return strdup("");            /* "1.9", "abc", "0x10" */
    if (pid <= 0) return strdup("");
    char b[32]; snprintf(b, sizeof b, "%lld", pid);
    return strdup(b);
}
char *slermes_cli_gateway_u_positive_pid(const char *arg) {
    return _pp_pid(arg);
}
char *slermes_cli_gateway_u_systemd_main_pid_from_props(const char *arg) {
    json_t *o = arg ? json_parse(arg, NULL) : NULL;
    const char *v = NULL; char num[32];
    if (o && json_is_object(o)) {
        json_t *pv = json_obj_get(o, "MainPID");
        if (pv && json_is_string(pv)) v = (pv->str_val && pv->str_val[0]) ? pv->str_val : "0";
        else if (pv && json_is_number(pv)) {
            double d = pv->num_val;
            if (d == (double)(long long)d) { snprintf(num, sizeof num, "%lld", (long long)d); v = num; }
            else v = "0";
        } else v = "0";
    } else v = "0";
    char *r = _pp_pid(v);
    if (o) json_free(o);
    return r;
}

/* ---- batch75: gateway platform/profile/systemd helpers ---- */

#include <time.h>

static const char *gw75_platform_str(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "platform") : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

/* PoP: gw75_is_windows_json @ slermes_cli/gateway.py:is_windows */
char *gw75_is_windows_json(const json_t *fx) {
    return strdup(strcmp(gw75_platform_str(fx), "win32") == 0 ? "True" : "False");
}

/* PoP: gw75_is_macos_json @ slermes_cli/gateway.py:is_macos */
char *gw75_is_macos_json(const json_t *fx) {
    return strdup(strcmp(gw75_platform_str(fx), "darwin") == 0 ? "True" : "False");
}

/* PoP: gw75_is_linux_json @ slermes_cli/gateway.py:is_linux */
char *gw75_is_linux_json(const json_t *fx) {
    return strdup(strncmp(gw75_platform_str(fx), "linux", 5) == 0 ? "True" : "False");
}

/* lexical Path.resolve(): unify separators, collapse . and .. components */
static void gw75_resolve_lexical(char *out, size_t cap, const char *in) {
    char buf[2048];
    size_t n = strlen(in);
    if (n >= sizeof buf) n = sizeof buf - 1;
    for (size_t i = 0; i < n; i++) buf[i] = in[i] == 92 ? '/' : in[i];
    buf[n] = 0;
    /* split into components */
    char *parts[128];
    size_t np = 0;
    const char *p = buf;
    int absolute = (p[0] == '/');
    /* drive-relative "C:foo" keeps drive as first component marker */
    char drive[4] = "";
    if (p[0] && p[1] == ':' && ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z'))) {
        drive[0] = p[0];
        drive[1] = ':';
        drive[2] = 0;
        p += 2;
        if (*p == '/') absolute = 1;
    }
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *st = p;
        while (*p && *p != '/') p++;
        size_t len = (size_t)(p - st);
        char *comp = (char *)malloc(len + 1);
        if (!comp || np >= 128) { free(comp); break; }
        memcpy(comp, st, len);
        comp[len] = 0;
        if (strcmp(comp, ".") == 0) {
            free(comp);
        } else if (strcmp(comp, "..") == 0) {
            free(comp);
            if (np > 0) free(parts[--np]);
        } else {
            parts[np++] = comp;
        }
    }
    size_t pos = 0;
    if (drive[0]) {
        memcpy(out + pos, drive, 2);
        pos += 2;
    }
    if (absolute) {
        if (pos < cap) out[pos++] = '/';
    }
    for (size_t i = 0; i < np; i++) {
        if (i > 0 && pos < cap) out[pos++] = '/';
        size_t l = strlen(parts[i]);
        if (pos + l < cap) { memcpy(out + pos, parts[i], l); pos += l; }
        free(parts[i]);
    }
    out[pos] = 0;
}

static int gw75_profile_id_ok(const char *s) {
    /* PROFILE_ID_RE = ^[a-z0-9][a-z0-9_-]{0,63}$ */
    size_t len = strlen(s);
    if (len == 0 || len > 64) return 0;
    if (!((s[0] >= 'a' && s[0] <= 'z') || (s[0] >= '0' && s[0] <= '9'))) return 0;
    for (size_t i = 1; i < len; i++) {
        char c = s[i];
        int ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!ok) return 0;
    }
    return 1;
}

static const char *gw75_profile_name(const char *home, const char *deflt, char *namebuf, size_t cap) {
    /* home.relative_to((default / "profiles").resolve()) with len(parts)==1 check */
    char prefix[2200];
    snprintf(prefix, sizeof prefix, "%s/profiles", deflt);
    char pp[2200];
    gw75_resolve_lexical(pp, sizeof pp, prefix);
    size_t pl = strlen(pp);
    if (strncmp(home, pp, pl) != 0 || home[pl] != '/') return NULL;
    const char *rest = home + pl + 1;
    if (strchr(rest, '/') != NULL) return NULL;
    if (!gw75_profile_id_ok(rest)) return NULL;
    snprintf(namebuf, cap, "%s", rest);
    return namebuf;
}

/* PoP: gw75_profile_arg_json @ slermes_cli/gateway.py:_profile_arg
 * fx = {slermes_home:str|null, home_seam:str, default_root:str|null, default_seam:str} */
char *gw75_profile_arg_json(const json_t *fx) {
    const json_t *hv = json_obj_get(fx, "slermes_home");
    const char *home_raw = (hv && hv->type == JSON_STRING && hv->str_val && hv->str_val[0] != 0)
        ? hv->str_val : NULL;
    if (!home_raw) {
        const json_t *sv = json_obj_get(fx, "home_seam");
        home_raw = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    }
    const json_t *dv = json_obj_get(fx, "default_root");
    const char *def_raw = (dv && dv->type == JSON_STRING && dv->str_val && dv->str_val[0] != 0)
        ? dv->str_val : NULL;
    if (!def_raw) {
        const json_t *sv = json_obj_get(fx, "default_seam");
        def_raw = (sv && sv->type == JSON_STRING && sv->str_val) ? sv->str_val : "";
    }
    char home[2048], deflt[2048];
    gw75_resolve_lexical(home, sizeof home, home_raw);
    gw75_resolve_lexical(deflt, sizeof deflt, def_raw);
    if (strcmp(home, deflt) == 0) return strdup("");
    char namebuf[256];
    const char *name = gw75_profile_name(home, deflt, namebuf, sizeof namebuf);
    if (!name) return strdup("");
    char *out = (char *)malloc(strlen(name) + 16);
    if (!out) return strdup("");
    snprintf(out, strlen(name) + 16, "--profile %s", name);
    return out;
}

extern unsigned char *hash_sha256(const unsigned char *data, size_t len);

/* PoP: gw75_profile_suffix_json @ slermes_cli/gateway.py:_profile_suffix
 * fx = {home:str, owns_bare:bool, default_seam:str}
 * hash input is str(resolved home) with Windows separators (twin platform). */
char *gw75_profile_suffix_json(const json_t *fx) {
    const json_t *ov = json_obj_get(fx, "owns_bare");
    if (ov && ov->type == JSON_BOOL && ov->bool_val) return strdup("");
    const json_t *hv = json_obj_get(fx, "home");
    const char *home_raw = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    const json_t *dv = json_obj_get(fx, "default_seam");
    const char *def_raw = (dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "";
    char home[2048], deflt[2048];
    gw75_resolve_lexical(home, sizeof home, home_raw);
    gw75_resolve_lexical(deflt, sizeof deflt, def_raw);
    char namebuf[256];
    const char *name = gw75_profile_name(home, deflt, namebuf, sizeof namebuf);
    if (name) return strdup(name);
    /* str(home) on this platform uses backslashes */
    char win[2048];
    size_t l = strlen(home);
    if (l >= sizeof win) l = sizeof win - 1;
    for (size_t i = 0; i < l; i++) win[i] = home[i] == '/' ? 92 : home[i];
    win[l] = 0;
    unsigned char *digest = hash_sha256((const unsigned char *)win, l);
    if (!digest) return strdup("");
    static const char HEX[] = "0123456789abcdef";
    char *out = (char *)malloc(32);
    if (!out) return strdup("");
    for (int i = 0; i < 4; i++) {
        out[i * 2] = HEX[digest[i] >> 4];
        out[i * 2 + 1] = HEX[digest[i] & 15];
    }
    out[8] = 0;
    free(digest);
    return out;
}

static double gw75_systemd_unit_us(const char *raw, int *ok) {
    *ok = 0;
    if (!raw || raw[0] == 0) return 0.0;
    /* raw.isdigit() fast path */
    int all_digit = 1;
    for (const char *p = raw; *p; p++) {
        if (!(*p >= '0' && *p <= '9')) { all_digit = 0; break; }
    }
    if (all_digit) {
        /* int(raw) may overflow python bigint arbitrarily; fixtures stay small */
        double d = strtod(raw, NULL);
        *ok = 1;
        return d;
    }
    static const struct { const char *name; double mult; } units[] = {
        {"us", 1.0}, {"ms", 1000.0}, {"s", 1000000.0}, {"sec", 1000000.0},
        {"min", 60000000.0}, {"h", 3600000000.0}, {"hr", 3600000000.0},
        {"d", 86400000000.0}, {"w", 604800000000.0},
        {"month", 2629800000000.0}, {"y", 31557600000000.0}, {NULL, 0}};
    double total = 0;
    char digits[128];
    char token[64];
    size_t dn = 0, tn = 0;
    digits[0] = 0;
    token[0] = 0;
    /* flush lambda inline via macro-like block */
    for (size_t idx = 0; ; idx++) {
        char ch = raw[idx];
        int at_end = (ch == 0);
        if (at_end) ch = ' ';
        if ((ch >= '0' && ch <= '9') || ch == '.') {
            if (tn > 0) {
                double mult = 1000000.0;
                int found = 0;
                if (token[0]) {
                    char low[64];
                    size_t lp = 0;
                    for (size_t k = 0; token[k] && lp + 1 < sizeof low; k++) {
                        char c = token[k];
                        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                        low[lp++] = c;
                    }
                    low[lp] = 0;
                    for (int u = 0; units[u].name; u++) {
                        if (strcmp(low, units[u].name) == 0) { mult = units[u].mult; found = 1; break; }
                    }
                    if (!found) return 0.0;
                }
                if (dn == 0) return 0.0;
                char *end = NULL;
                double dv = strtod(digits, &end);
                if (end == digits || *end != 0) return 0.0;
                double add = dv * mult;
                if (!(add >= -1.7976931348623157e308 && add <= 1.7976931348623157e308)) return 0.0;
                total += (double)(long long)add;
                dn = 0; tn = 0; digits[0] = 0; token[0] = 0;
            }
            if (dn + 1 < sizeof digits) { digits[dn++] = ch; digits[dn] = 0; }
        } else if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) {
            if (tn + 1 < sizeof token) { token[tn++] = ch; token[tn] = 0; }
        } else {
            if (dn > 0) {
                double mult = 1000000.0;
                int found = 0;
                if (token[0]) {
                    char low[64];
                    size_t lp = 0;
                    for (size_t k = 0; token[k] && lp + 1 < sizeof low; k++) {
                        char c = token[k];
                        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
                        low[lp++] = c;
                    }
                    low[lp] = 0;
                    for (int u = 0; units[u].name; u++) {
                        if (strcmp(low, units[u].name) == 0) { mult = units[u].mult; found = 1; break; }
                    }
                    if (!found) return 0.0;
                }
                char *end = NULL;
                double dv = strtod(digits, &end);
                if (end == digits || *end != 0) return 0.0;
                double add = dv * mult;
                if (!(add >= -1.7976931348623157e308 && add <= 1.7976931348623157e308)) return 0.0;
                total += (double)(long long)add;
                dn = 0; tn = 0; digits[0] = 0; token[0] = 0;
            }
        }
        if (at_end) break;
    }
    if (!(total > 0)) return 0.0;
    *ok = 1;
    return total;
}

/* PoP: gw75_systemd_wait_json @ slermes_cli/gateway.py:_systemd_restart_wait_timeout
 * fx = {props:{RestartUSec, TimeoutStartUSec}} */
char *gw75_systemd_wait_json(const json_t *fx) {
    const json_t *props = json_obj_get(fx, "props");
    static const char *const names[] = {"RestartUSec", "TimeoutStartUSec", NULL};
    double budget = 0.0;
    for (int i = 0; names[i]; i++) {
        const json_t *rv = props ? json_obj_get(props, names[i]) : NULL;
        const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
        int ok = 0;
        double us = gw75_systemd_unit_us(raw, &ok);
        if (ok) budget += us / 1000000.0;
    }
    double total = 60.0 + budget;
    char buf[64];
    long long iv = (long long)total;
    if ((double)iv == total && total > -1.0e16 && total < 1.0e16) {
        snprintf(buf, sizeof buf, "%lld.0", iv);
    } else {
        /* python repr(): shortest string that round-trips */
        int done = 0;
        for (int prec = 15; prec <= 17 && !done; prec++) {
            char tmp[64];
            snprintf(tmp, sizeof tmp, "%.*g", prec, total);
            if (strtod(tmp, NULL) == total) {
                snprintf(buf, sizeof buf, "%s", tmp);
                done = 1;
            }
        }
        if (!done) snprintf(buf, sizeof buf, "%.17g", total);
    }
    return strdup(buf);
}

/* ---- batch76: named profile served-by-multiplexer probe ---- */

/* normalize_profile_name mirror: returns NULL (and sets *err) on ValueError:
 * non-string input or empty-after-strip. Fixture profile fields are strings. */
static int gw76_normalize(const json_t *v, char *out, size_t cap) {
    if (!v || v->type != JSON_STRING || !v->str_val) return 0;
    const char *s = v->str_val;
    while (*s == ' ' || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == 9 || s[len - 1] == 10 || s[len - 1] == 13 ||
                       s[len - 1] == 11 || s[len - 1] == 12)) len--;
    if (len == 0) return 0;
    size_t p = 0;
    for (size_t i = 0; i < len && p + 1 < cap; i++) {
        char c = s[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        out[p++] = c;
    }
    out[p] = 0;
    if (strcmp(out, "default") == 0) return 1;
    return 1;
}

static const char *gw76_str_or_null(const json_t *o, const char *key) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

/* PoP: gw76_named_profile_served_json @ slermes_cli/gateway.py:named_profile_served_by_running_multiplexer
 * fx = {profile_name:str|null, current_profile:str|null, current_raises:bool,
 *       host_label:str|null (null = no host gateway record), root_raises:bool,
 *       live_pid:int|null, recorded:list[str]|null, explicit_flag:any}
 * Renders "True"/"False", or the ERROR:ValueError raise-spec when the host
 * branch normalizes an empty/non-string label outside the try. */
char *gw76_named_profile_served_json(const json_t *fx) {
    const json_t *pnv = json_obj_get(fx, "profile_name");
    const char *suffix = NULL;
    char sufbuf[256];
    if (pnv && pnv->type != JSON_NULL) {
        suffix = (pnv->type == JSON_STRING && pnv->str_val) ? pnv->str_val : "";
        snprintf(sufbuf, sizeof sufbuf, "%s", suffix);
    } else {
        const json_t *cr = json_obj_get(fx, "current_raises");
        if (cr && cr->type == JSON_BOOL && cr->bool_val) return strdup("False");
        const char *cp = gw76_str_or_null(fx, "current_profile");
        snprintf(sufbuf, sizeof sufbuf, "%s", cp ? cp : "");
    }
    suffix = sufbuf;
    if (suffix[0] == 0 || strcmp(suffix, "default") == 0) return strdup("False");
    const char *host_label = gw76_str_or_null(fx, "host_label");
    const json_t *hlv = json_obj_get(fx, "host_label");
    int has_host = hlv && hlv->type != JSON_NULL;
    if (has_host) {
        char n1[256], n2[256];
        if (!gw76_normalize(hlv, n1, sizeof n1)) return strdup("ERROR:ValueError");
        json_t *tmp = json_object();
        json_set(tmp, "s", json_string(suffix));
        int ok2 = gw76_normalize(json_obj_get(tmp, "s"), n2, sizeof n2);
        json_free(tmp);
        if (!ok2) return strdup("ERROR:ValueError");
        if (strcmp(n1, n2) != 0) return strdup("True");
    }
    const json_t *rr = json_obj_get(fx, "root_raises");
    if (rr && rr->type == JSON_BOOL && rr->bool_val) return strdup("False");
    const json_t *lp = json_obj_get(fx, "live_pid");
    if (!lp || lp->type == JSON_NULL) return strdup("False");
    const json_t *rec = json_obj_get(fx, "recorded");
    if (rec && rec->type != JSON_NULL) {
        char want[256];
        json_t *tmp = json_object();
        json_set(tmp, "s", json_string(suffix));
        int ok = gw76_normalize(json_obj_get(tmp, "s"), want, sizeof want);
        json_free(tmp);
        if (!ok) return strdup("False");
        if (rec->type == JSON_ARRAY) {
            for (size_t i = 0; i < rec->c.count; i++) {
                char cand[256];
                if (!gw76_normalize(rec->c.items[i], cand, sizeof cand)) return strdup("False");
                if (strcmp(cand, want) == 0) return strdup("True");
            }
        }
        return strdup("False");
    }
    const json_t *ef = json_obj_get(fx, "explicit_flag");
    return strdup((ef && ef->type == JSON_BOOL && ef->bool_val) ? "True" : "False");
}
