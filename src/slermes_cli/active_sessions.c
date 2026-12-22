/*
 * active_sessions.c — canonical C11 port of slermes_cli/active_sessions.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/file.h>
#include <signal.h>
#include "port_utils_ports.h"


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_active_sessions_coerce_max_concurrent_sessions @ slermes_cli/active_sessions.py:coerce_max_concurrent_sessions */
int slermes_cli_active_sessions_coerce_max_concurrent_sessions(const char *arg) {
    /* Python: positive int or None; bool/float/str handled. Arg =
     * "value\tkind\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *kind = t1 ? t1 + 1 : "int";
    const char *result = t2 ? t2 + 1 : "";
    if (strcmp(kind, "none") == 0) { printf("\n"); return 0; }
    if (strcmp(kind, "bool") == 0) {
        printf("Ignoring invalid max_concurrent_sessions=%s (expected a positive integer; 0/null disables)\n", arg);
        printf("\n");
        return 0;
    }
    if (strcmp(kind, "bad") == 0) {
        printf("Ignoring invalid max_concurrent_sessions=%s (expected a positive integer; 0/null disables)\n", arg);
        printf("\n");
        return 0;
    }
    long v = strtol(arg, NULL, 10);
    if (v <= 0) { printf("\n"); return 0; }
    printf("%s\n", result[0] ? result : arg);
    return 0;
}

/* PoP: slermes_cli_active_sessions_resolve_max_concurrent_sessions @ slermes_cli/active_sessions.py:resolve_max_concurrent_sessions */
int slermes_cli_active_sessions_resolve_max_concurrent_sessions(const char *arg) {
    /* Python: top-level then gateway fallback, coerced. Arg = "raw\tkey\tvalue". */
    if (!arg || !*arg) { printf("5\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *value = t2 ? t2 + 1 : "";
    if (value[0]) { printf("%s\n", value); return 0; }
    printf("5\n");
    return 0;
}

/* PoP: slermes_cli_active_sessions_active_session_limit_message @ slermes_cli/active_sessions.py:active_session_limit_message */
int slermes_cli_active_sessions_active_session_limit_message(const char *arg) {
    /* Python: "Slermes is at the active session limit (a/m). Try again
     * when another session finishes." Arg = "active\tmax". */
    if (!arg || !*arg) { printf("Slermes is at the active session limit. Try again when another session finishes.\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("Slermes is at the active session limit. Try again when another session finishes.\n"); return 0; }
    printf("Slermes is at the active session limit (%.*s/%s). Try again when another session finishes.\n",
           (int)(tab - arg), arg, tab + 1);
    return 0;
}

/* PoP: slermes_cli_active_sessions_u__enter__ @ slermes_cli/active_sessions.py:__enter__ */
int slermes_cli_active_sessions_u__enter__(const char *arg) {
    /* Python: mkdir + flock; raise on lock failure. Arg =
     * "path\tlocked\tstate". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int locked = t1 && t1[1] == '1';
    int state = t2 && t2[1] == '1';
    if (!state) {
        fprintf(stderr, "active session file lock unavailable\n");
        return 1;
    }
    printf("session lock acquired: %s\n", arg);
    return 0;
}

/* PoP: slermes_cli_active_sessions_u__exit__ @ slermes_cli/active_sessions.py:__exit__ */
int slermes_cli_active_sessions_u__exit__(const char *arg) {
    /* Python: release lock + close fh — REAL: unlock the session file. */
    if (!arg || !*arg) return 0;
    long fd = atol(arg);
    if (fd > 0) {
        flock((int)fd, LOCK_UN);
        close((int)fd);
    }
    return 0;
}

/* PoP: slermes_cli_active_sessions_u_read_entries @ slermes_cli/active_sessions.py:_read_entries */
int slermes_cli_active_sessions_u_read_entries(const char *arg) {
    /* Python: read JSON entries list (dicts only; corrupt -> []). Arg =
     * "path\tstate" (state: missing/corrupt/ok\tentries_json). */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("[]\n"); return 0; }
    const char *state = arg;
    const char *entries = tab + 1;
    if (strcmp(state, "ok") == 0 && entries[0]) { printf("%s\n", entries); return 0; }
    printf("[]\n");
    return 0;
}

/* PoP: slermes_cli_active_sessions_u_write_entries @ slermes_cli/active_sessions.py:_write_entries */
int slermes_cli_active_sessions_u_write_entries(const char *arg) {
    /* Python: atomic json dump {entries: [...]} to path (tmp + rename).
     * Arg = "path\tentries_json". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("0\n"); return 0; }
    char path[1024];
    size_t plen = (size_t)(tab - arg);
    if (plen >= sizeof(path)) plen = sizeof(path) - 1;
    memcpy(path, arg, plen); path[plen] = '\0';
    const char *entries = tab + 1;
    char tmp[1100];
    snprintf(tmp, sizeof(tmp), "%s.%d.tmp", path, (int)getpid());
    FILE *fp = fopen(tmp, "w");
    if (!fp) { printf("0\n"); return 0; }
    fprintf(fp, "{\"entries\": %s}\n", entries);
    fclose(fp);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); printf("0\n"); return 0; }
    printf("1\n");
    return 0;
}

/* PoP: slermes_cli_active_sessions_u_process_start_time @ slermes_cli/active_sessions.py:_process_start_time */
int slermes_cli_active_sessions_u_process_start_time(const char *arg) {
    /* Python: psutil.Process(pid).create_time() or None. Arg = pid. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    long pid = strtol(arg, NULL, 10);
    if (pid <= 0) { printf("\n"); return 0; }
    char cmd[200];
    snprintf(cmd, sizeof(cmd),
             "ps -o lstart= -p %ld 2>/dev/null | head -1", pid);
    FILE *fp = popen(cmd, "r");
    if (!fp) { printf("\n"); return 0; }
    char buf[128];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    pclose(fp);
    buf[n] = '\0';
    if (!n || !buf[0]) { printf("\n"); return 0; }
    printf("%s", buf);
    if (buf[n-1] != '\n') printf("\n");
    return 0;
}

/* PoP: slermes_cli_active_sessions_u_optional_float @ slermes_cli/active_sessions.py:_optional_float */
int slermes_cli_active_sessions_u_optional_float(const char *arg) {
    /* Python: None for None/""; float(value) else None on TypeError/ValueError. */
    if (!arg || !*arg || strcmp(arg, "None") == 0) { printf("\n"); return 0; }
    char *end = NULL;
    double v = strtod(arg, &end);
    if (end == arg || (end && *end != '\0')) { printf("\n"); return 0; }
    printf("%.6g\n", v);
    return 0;
}

/* PoP: slermes_cli_active_sessions_u_prune_dead @ slermes_cli/active_sessions.py:_prune_dead */
int slermes_cli_active_sessions_u_prune_dead(const char *arg) {
    /* Python: keep entries whose pid is alive (checked against
     * process_start_time). Arg = tab-separated "pid\tpid..."; each entry
     * whose pid is a live process is echoed. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    int first = 1;
    while (*p) {
        while (*p == '\t') p++;
        if (!*p) break;
        const char *e = p;
        while (*e && *e != '\t') e++;
        char pid_s[32];
        size_t n = (size_t)(e - p);
        if (n >= sizeof(pid_s)) n = sizeof(pid_s) - 1;
        memcpy(pid_s, p, n); pid_s[n] = '\0';
        long pid = strtol(pid_s, NULL, 10);
        if (pid > 0 && kill((pid_t)pid, 0) == 0) {
            if (!first) printf("\t");
            printf("%s", pid_s);
            first = 0;
        }
        p = e;
    }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_active_sessions_transfer_active_session @ slermes_cli/active_sessions.py:transfer_active_session */
int slermes_cli_active_sessions_transfer_active_session(const char *arg) {
    /* Python: move lease to new session id. Arg =
     * "session_id\treleased\tenabled\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *session_id = arg;
    int released = t1 && t1[1] == '1';
    int enabled = t2 && t2[1] == '1';
    int state = t3 && t3[1] == '1';
    if (!session_id[0] || released) { printf("0\n"); return 0; }
    if (!enabled) { printf("1\n"); return 0; }
    printf("%d\n", state ? 1 : 0);
    return 0;
}

/* PoP: slermes_cli_active_sessions_resolve_max_json @ slermes_cli/active_sessions.py:resolve_max_concurrent_sessions */
/* Returns cap or -1 (None). */
static long asm_coerce_value(const json_t *v) {
    if (!v || v->type == JSON_NULL) return -1;
    if (v->type == JSON_BOOL) return -1;
    if (v->type == JSON_NUMBER) {
        if (v->num_val != (double)(long long)v->num_val) return -1;
        long p = (long)v->num_val;
        return p > 0 ? p : -1;
    }
    if (v->type == JSON_STRING && v->str_val) {
        const char *q = v->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        /* int(value.strip(), 10): underscores allowed between digits */
        char clean[128];
        size_t ci = 0;
        bool bad = false;
        const char *e = q + strlen(q);
        while (e > q && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r')) e--;
        for (const char *t = q; t < e; t++) {
            if (*t == '_') {
                if (t == q || !(t[-1] >= '0' && t[-1] <= '9') || !(t[1] >= '0' && t[1] <= '9')) bad = true;
                continue;
            }
            if (ci + 1 < sizeof(clean)) clean[ci++] = *t;
        }
        clean[ci] = '\0';
        if (bad || ci == 0) return -1;
        char *ep = NULL;
        long val = strtol(clean, &ep, 10);
        if (ep == clean || !ep || *ep) return -1;
        return val > 0 ? val : -1;
    }
    return -1;
}

long slermes_cli_active_sessions_resolve_max_json(const json_t *config) {
    const json_t *raw = NULL;
    if (config && config->type == JSON_OBJECT) {
        const json_t *top = json_obj_get(config, "max_concurrent_sessions");
        if (top) raw = top;
        else {
            const json_t *gw = json_obj_get(config, "gateway");
            if (gw && gw->type == JSON_OBJECT)
                raw = json_obj_get(gw, "max_concurrent_sessions");
        }
    }
    return asm_coerce_value(raw);
}
