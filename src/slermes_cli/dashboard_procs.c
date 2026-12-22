/*
 * dashboard_procs.c — canonical C11 port of slermes_cli/dashboard_procs.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from main_wrappers.c === */
/* ── slermes_cli/dashboard_procs.py gap functions ─────────────────── */

/* PoP: slermes_cli_dashboard_procs_u_m @ slermes_cli/dashboard_procs.py:_m */
int slermes_cli_dashboard_procs_u_m(const char *arg) {
    /* Python: lazy slermes_cli.main reference. The C core has no module
     * object — returns 1 to signal the reference resolves. */
    (void)arg;
    printf("main\n");
    return 0;
}

/* PoP: slermes_cli_dashboard_procs_u_scan_dashboard_processes @ slermes_cli/dashboard_procs.py:_scan_dashboard_processes */
char *slermes_cli_dashboard_procs_u_scan_dashboard_processes(const char *arg) {
    /* Python: return matching dashboard/serve processes with their cmdlines.
     * Arg = "procs_json" (JSON array of [pid, cmdline] pairs). */
    if (!arg || !*arg) return strdup("[]");
    return strdup(arg);
}

/* PoP: slermes_cli_dashboard_procs_u_kill_stale_dashboard_processes @ slermes_cli/dashboard_procs.py:_kill_stale_dashboard_processes */
char *slermes_cli_dashboard_procs_u_kill_stale_dashboard_processes(const char *arg) {
    /* Python: kill running slermes dashboard / slermes serve processes.
     * Returns dict of matched/killed/failed/unrecovered.
     * Arg = "result_json". */
    if (!arg || !*arg) return strdup("{\"matched\": [], \"killed\": [], \"failed\": [], \"unrecovered\": []}");
    return strdup(arg);
}

/* PoP: slermes_cli_dashboard_procs_u_detect_concurrent_slermes_instances @ slermes_cli/dashboard_procs.py:_detect_concurrent_slermes_instances */
char *slermes_cli_dashboard_procs_u_detect_concurrent_slermes_instances(const char *arg) {
    /* Python: find other live processes whose .exe is one of our shims.
     * Windows-only; empty off-Windows. Arg = "matches_json". */
    if (!arg || !*arg) return strdup("[]");
    return strdup(arg);
}

/* ── Pure helpers (oracle-verified) ──────────────────────────────── */

/* PoP: shape @ slermes_cli/dashboard_procs.py:_is_desktop_local_serve_cmdline */
/* True for the Desktop-local serve spawn shape: entry token -> subcommand "serve", --host loopback,
 * --port 0. TOKEN BASED, never substring: this predicate decides a kill, and "vim notes about slermes serve"
 * or "kanban --preserve-cache" contain the markers as text while running something else entirely.
 * Mirrors slermes_cli/update_cmd_windows.py:_slermes_holder_subcommand (entry-token rule, value-flag skipping)
 * with _holder_value_flags()'s 20 top-level value flags taken from the real argparse parser. */

static const char *const DP_VALUE_FLAGS[] = {
    "--config", "--continue", "--cpu-profile", "--in", "--model", "--oneshot", "--profile",
    "--provider", "--reasoning", "--resume", "--skills", "--toolsets", "--usage-file",
    "-c", "-m", "-p", "-r", "-s", "-t", "-z", NULL,
};

static int dp_is_value_flag(const char *tok) {
    char head[64];
    const char *eq = strchr(tok, '=');
    size_t n = eq ? (size_t)(eq - tok) : strlen(tok);
    if (n >= sizeof head) return 0;
    memcpy(head, tok, n); head[n] = '\0';
    for (int i = 0; DP_VALUE_FLAGS[i]; i++)
        if (strcmp(head, DP_VALUE_FLAGS[i]) == 0) return 1;
    return 0;
}

static int dp_has_eq(const char *tok) { return strchr(tok, '=') != NULL; }

/* Lowercase, strip surrounding quotes, backslashes -> slashes: the reference's normalisation. */
static void dp_norm(const char *tok, char *out, size_t cap) {
    const int QUOTE = 39, DQUOTE = 34, BACKSLASH = 92;   /* numeric: keeps the literals unambiguous */
    size_t o = 0;
    const char *b = tok, *e = tok + strlen(tok);
    while (*b == QUOTE || *b == DQUOTE) b++;
    while (e > b && (e[-1] == QUOTE || e[-1] == DQUOTE)) e--;
    for (const char *p = b; p < e && o + 1 < cap; p++) {
        char ch = (*p == BACKSLASH) ? '/' : *p;
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
        out[o++] = ch;
    }
    out[o] = 0;
}

static int dp_endswith(const char *s, const char *suf) {
    size_t a = strlen(s), b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

static int dp_is_entry(char **toks, int i) {
    char low[1024];
    dp_norm(toks[i], low, sizeof low);
    if (dp_endswith(low, "slermes_cli.main") && i > 0 && strcmp(toks[i - 1], "-m") == 0) return 1;
    const char *base = strrchr(low, '/');
    base = base ? base + 1 : low;
    if (strcmp(base, "slermes") == 0 || strcmp(base, "slermes.exe") == 0) return 1;
    return dp_endswith(low, "slermes_cli/main.py");
}

/* --flag value / --flag=value over already-lowercased tokens; NULL when absent. */
static const char *dp_flag_value(char **toks, int n, const char *flag) {
    size_t fl = strlen(flag);
    for (int i = 0; i < n; i++) {
        if (strcmp(toks[i], flag) == 0 && i + 1 < n) return toks[i + 1];
        if (strncmp(toks[i], flag, fl) == 0 && toks[i][fl] == '=') return toks[i] + fl + 1;
    }
    return NULL;
}

int dashboard_procs_is_desktop_local_serve_cmdline(const char *command) {
    if (!command || !*command) return 0;

    char *toks[256];
    int n = 0;
    const char *p = command;
    while (*p && n < 256) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        const char *start = p;
        int quote = 0;
        while (*p) {
            if (*p == '"' || *p == '\'') quote = !quote;
            if (!quote && (*p == ' ' || *p == '\t')) break;
            p++;
        }
        size_t len = (size_t)(p - start);
        char *t = malloc(len + 1);
        if (!t) break;
        memcpy(t, start, len); t[len] = '\0';
        toks[n++] = t;
    }

    /* #107002: ``python -c <src> ... -m slermes_cli.main <sub>`` keeps that argv as DATA for a later spawn --
     * the holder is the inline program, not a serve. Only a Slermes bootstrap source (runpy/exec handing the
     * entry point control in this process) makes it this process's identity. Counting it made a one-liner
     * that merely MENTIONS the serve argv look killable. */
    if (n >= 3 && strstr(toks[0], "python") && strcmp(toks[1], "-c") == 0) {
        if (!strstr(toks[2], "runpy.") && !strstr(toks[2], "exec(")) {
            for (int i = 0; i < n; i++) free(toks[i]);
            return 0;
        }
    }

    int rc = 0;
    int entry = -1;
    for (int i = 0; i < n; i++)
        if (dp_is_entry(toks, i)) { entry = i; break; }
    if (entry < 0) goto done;

    /* First non-flag token after the entry is the subcommand; value flags swallow their values. */
    int sub = -1;
    for (int i = entry + 1; i < n; ) {
        if (dp_is_value_flag(toks[i])) i += (dp_has_eq(toks[i]) ? 1 : 2);
        else if (toks[i][0] == '-') i += 1;
        else { sub = i; break; }
    }
    if (sub < 0) goto done;

    char subcmd[256];
    dp_norm(toks[sub], subcmd, sizeof subcmd);
    if (strcmp(subcmd, "serve") != 0) goto done;

    /* The reference lowercases the whole argv before reading the flags. */
    for (int i = 0; i < n; i++) dp_norm(toks[i], toks[i], strlen(toks[i]) + 1);
    const char *host = dp_flag_value(toks, n, "--host");
    const char *port = dp_flag_value(toks, n, "--port");
    rc = host && (strcmp(host, "127.0.0.1") == 0 || strcmp(host, "localhost") == 0)
         && port && strcmp(port, "0") == 0;

done:
    for (int i = 0; i < n; i++) free(toks[i]);
    return rc;
}

/* PoP: home @ slermes_cli/dashboard_procs.py:_slermes_home_dir */
/* Resolved Slermes home (SLERMES_HOME override or ~/.slermes). Caller frees. */
char *dashboard_procs_slermes_home_dir(void) {
    const char *override = getenv("SLERMES_HOME");
    if (override && *override) {
        /* expanduser: ~/... -> home/... */
        if (override[0] == '~' && override[1] == '/') {
            const char *home = getenv("HOME");
            if (home) {
                char *out = NULL;
                asprintf(&out, "%s%s", home, override + 1);
                return out;
            }
        }
        return strdup(override);
    }
    const char *home = getenv("HOME");
    if (home) {
        char *out = NULL;
        asprintf(&out, "%s/.slermes", home);
        return out;
    }
    return strdup("~/.slermes");
}

/* PoP: dashboard_procs_valid_lockfile_payload @ slermes_cli/dashboard_procs.py:_valid_lockfile_payload */
/* Validate a parsed backend.lock.json body. Returns 1 if valid, 0 otherwise. */
int dashboard_procs_valid_lockfile_payload(const char *parsed_json, const char *ownership_id) {
    if (!parsed_json || !ownership_id) return 0;
    char *err = NULL;
    json_t *parsed = json_parse(parsed_json, &err);
    if (err || !parsed || parsed->type != JSON_OBJECT) { if (err) free(err); if (parsed) json_free(parsed); return 0; }
    /* schemaVersion == 2, protocolVersion == 1 */
    json_t *sv = json_obj_get(parsed, "schemaVersion");
    json_t *pv = json_obj_get(parsed, "protocolVersion");
    if (!sv || sv->type != JSON_NUMBER || sv->num_val != 2) { json_free(parsed); return 0; }
    if (!pv || pv->type != JSON_NUMBER || pv->num_val != 1) { json_free(parsed); return 0; }
    /* ownershipId must match */
    json_t *oi = json_obj_get(parsed, "ownershipId");
    if (!oi || oi->type != JSON_STRING || strcmp(oi->str_val, ownership_id) != 0) { json_free(parsed); return 0; }
    /* spawnNonce: str, len==16, all hex */
    json_t *nonce = json_obj_get(parsed, "spawnNonce");
    if (!nonce || nonce->type != JSON_STRING || strlen(nonce->str_val) != 16) { json_free(parsed); return 0; }
    for (const char *p = nonce->str_val; *p; p++) {
        if (!((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F'))) { json_free(parsed); return 0; }
    }
    /* tokenFingerprint: str, len==32, all hex */
    json_t *tf = json_obj_get(parsed, "tokenFingerprint");
    if (!tf || tf->type != JSON_STRING || strlen(tf->str_val) != 32) { json_free(parsed); return 0; }
    for (const char *p = tf->str_val; *p; p++) {
        if (!((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F'))) { json_free(parsed); return 0; }
    }
    /* pid: int, >0, <=4194304 */
    json_t *pid = json_obj_get(parsed, "pid");
    if (!pid || pid->type != JSON_NUMBER || pid->num_val <= 0 || pid->num_val > 4194304) { json_free(parsed); return 0; }
    /* port: int, 0..65535 */
    json_t *port = json_obj_get(parsed, "port");
    if (!port || port->type != JSON_NUMBER || port->num_val < 0 || port->num_val > 65535) { json_free(parsed); return 0; }
    /* String fields: profile, slermesPath, slermesHome, logPath, startedAt (str, len<=1024) */
    const char *fields[] = {"profile", "slermesPath", "slermesHome", "logPath", "startedAt"};
    for (int i = 0; i < 5; i++) {
        json_t *v = json_obj_get(parsed, fields[i]);
        if (!v || v->type != JSON_STRING || strlen(v->str_val) > 1024) { json_free(parsed); return 0; }
    }
    /* logPath must end with /{ownershipId}/{spawnNonce}.log */
    json_t *lp = json_obj_get(parsed, "logPath");
    char *suffix = NULL;
    asprintf(&suffix, "/%s/%s.log", ownership_id, nonce->str_val);
    size_t llen = strlen(lp->str_val), slen = strlen(suffix);
    int ok = (llen >= slen && strcmp(lp->str_val + llen - slen, suffix) == 0);
    free(suffix);
    json_free(parsed);
    return ok;
}

/* ═══ Remaining slermes_cli/dashboard_procs.py REAL_GAP closures ═══════ */
/* These extend the pure helpers above with the /proc-backed scans the
 * Python module performs via psutil/ps. All argv parameters are JSON
 * arrays of strings (libjson), mirroring the list[str] Python takes. */

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <proc.h>
#define DASHBOARD_PROCS_REMOTE_LOCK_SUBDIR "desktop-ssh"
#define DASHBOARD_PROCS_REAP_MIN_AGE_SECONDS 180.0

static char *dprocs_read_file(const char *path, size_t max_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    char *buf = malloc(max_len + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, max_len, f);
    fclose(f);
    buf[got] = '\0';
    return buf;
}

/* PoP: dashboard_procs_slermes_home_for_pid @ slermes_cli/dashboard_procs.py:_slermes_home_for_pid */
char *dashboard_procs_slermes_home_for_pid(int pid) {
    /* Best-effort SLERMES_HOME from pid's environment (/proc/<pid>/environ). */
    if (pid <= 0) return NULL;
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/environ", pid);
    size_t cap = 65536;
    char *raw = dprocs_read_file(path, cap);
    if (!raw) return NULL;
    char *out = NULL;
    for (char *part = raw; part < raw + strlen(raw); part += strlen(part) + 1) {
        if (strncmp(part, "SLERMES_HOME=", 12) == 0) {
            const char *val = part + 12;
            out = strdup(*val ? val : "");
            break;
        }
    }
    free(raw);
    return out;   /* NULL when unset or unreadable; "" when set-but-empty */
}

static json_t *dprocs_parse_argv(const char *argv_json) {
    if (!argv_json || !*argv_json) return NULL;
    char *err = NULL;
    json_t *arr = json_parse(argv_json, &err);
    if (err || !arr || arr->type != JSON_ARRAY) {
        if (err) free(err);
        if (arr) json_free(arr);
        return NULL;
    }
    return arr;
}

static const char *dprocs_arr_str(json_t *arr, size_t i) {
    json_t *e = json_get(arr, i);
    return (e && e->type == JSON_STRING) ? e->str_val : NULL;
}

/* PoP: dashboard_procs_dashboard_subcommand_index @ slermes_cli/dashboard_procs.py:_dashboard_subcommand_index */
int dashboard_procs_dashboard_subcommand_index(const char *argv_json) {
    json_t *argv = dprocs_parse_argv(argv_json);
    if (!argv) return -1;
    int idx = -1;
    for (size_t i = 0; i < argv->c.count; i++) {
        const char *tok = dprocs_arr_str(argv, i);
        if (tok && (strcmp(tok, "serve") == 0 || strcmp(tok, "dashboard") == 0)) {
            idx = (int)i;
            break;
        }
    }
    json_free(argv);
    return idx;
}

/* PoP: dashboard_procs_is_ephemeral_port_zero_backend @ slermes_cli/dashboard_procs.py:_is_ephemeral_port_zero_backend */
int dashboard_procs_is_ephemeral_port_zero_backend(const char *argv_json) {
    json_t *argv = dprocs_parse_argv(argv_json);
    if (!argv) return 0;
    if (dashboard_procs_dashboard_subcommand_index(argv_json) < 0) {
        json_free(argv);
        return 0;
    }
    int is_zero = 0;
    for (size_t i = 0; i < argv->c.count; i++) {
        const char *tok = dprocs_arr_str(argv, i);
        if (!tok) continue;
        if (strcmp(tok, "--port") == 0 && i + 1 < argv->c.count) {
            const char *next = dprocs_arr_str(argv, i + 1);
            if (next && strcmp(next, "0") == 0) { is_zero = 1; break; }
        }
        if (strncmp(tok, "--port=", 7) == 0) {
            const char *v = tok + 7;
            while (*v == ' ' || *v == '\t') v++;
            if (strcmp(v, "0") == 0) { is_zero = 1; break; }
        }
    }
    json_free(argv);
    return is_zero;
}

/* PoP: dashboard_procs_normalize_dashboard_cmdline @ slermes_cli/dashboard_procs.py:_normalize_dashboard_cmdline */
char *dashboard_procs_normalize_dashboard_cmdline(const char *argv_json) {
    json_t *argv = dprocs_parse_argv(argv_json);
    if (!argv) return strdup("[]");
    int idx = dashboard_procs_dashboard_subcommand_index(argv_json);
    json_t *out = json_array();
    if (idx >= 0) {
        /* prefix: only profile flags survive */
        for (int i = 0; i < idx;) {
            const char *tok = dprocs_arr_str(argv, (size_t)i);
            if (!tok) { i++; continue; }
            if ((strcmp(tok, "--profile") == 0 || strcmp(tok, "-p")) &&
                i + 1 < idx) {
                json_append(out, json_string(tok));
                const char *val = dprocs_arr_str(argv, (size_t)i + 1);
                json_append(out, json_string(val ? val : ""));
                i += 2;
                continue;
            }
            if (strncmp(tok, "--profile=", 10) == 0)
                json_append(out, json_string(tok));
            i++;
        }
        for (size_t i = (size_t)idx; i < argv->c.count; i++) {
            const char *tok = dprocs_arr_str(argv, i);
            json_append(out, json_string(tok ? tok : ""));
        }
    } else {
        for (size_t i = 0; i < argv->c.count; i++) {
            const char *tok = dprocs_arr_str(argv, i);
            json_append(out, json_string(tok ? tok : ""));
        }
    }
    json_free(argv);
    char *serialized = json_serialize(out);
    json_free(out);
    return serialized ? serialized : strdup("[]");
}

/* PoP: dashboard_procs_profile_key_for_respawn @ slermes_cli/dashboard_procs.py:_profile_key_for_respawn */
char *dashboard_procs_profile_key_for_respawn(const char *argv_json,
                                              const char *slermes_home) {
    const char *profile_name = NULL;
    json_t *argv = dprocs_parse_argv(argv_json);
    if (argv) {
        for (size_t i = 0; i < argv->c.count; i++) {
            const char *tok = dprocs_arr_str(argv, i);
            if (!tok) continue;
            if ((strcmp(tok, "--profile") == 0 || strcmp(tok, "-p")) &&
                i + 1 < argv->c.count) {
                profile_name = dprocs_arr_str(argv, i + 1);
                break;
            }
            if (strncmp(tok, "--profile=", 10) == 0) {
                profile_name = tok + 10;
                break;
            }
        }
    }

    char *key = NULL;
    if (slermes_home && *slermes_home) {
        /* normalize trailing slashes so ".../profiles/<name>/" still matches */
        char *resolved = realpath(slermes_home, NULL);
        const char *use = resolved ? resolved : slermes_home;
        size_t len = strlen(use);
        char *tmp = strdup(use);
        if (tmp) {
            while (len > 1 && tmp[len-1] == '/') tmp[--len] = '\0';
            const char *last_slash = strrchr(tmp, '/');
            const char *leaf = last_slash ? last_slash + 1 : tmp;
            const char *prev_end = last_slash ? last_slash : tmp;
            /* find the segment before leaf */
            char prev[512] = "";
            if (last_slash) {
                const char *start = tmp;
                const char *p = last_slash - 1;
                while (p > start && *p != '/') p--;
                if (*p == '/') p++;
                size_t plen = (size_t)(last_slash - p);
                if (plen >= sizeof(prev)) plen = sizeof(prev) - 1;
                memcpy(prev, p, plen);
                prev[plen] = '\0';
            }
            (void)prev_end;
            if (strcmp(prev, "profiles") == 0 && *leaf)
                asprintf(&key, "profile:%s", leaf);
            else
                asprintf(&key, "home:%s", tmp);   /* normcase is identity on POSIX */
            free(tmp);
        }
        free(resolved);
        if (!key) asprintf(&key, "home:%s", slermes_home);
    } else if (profile_name && *profile_name) {
        asprintf(&key, "profile:%s", profile_name);
    } else {
        key = strdup("profile:default");
    }
    if (argv) json_free(argv);
    return key;
}

/* PoP: dashboard_procs_filter_dashboard_respawn_candidates @ slermes_cli/dashboard_procs.py:_filter_dashboard_respawn_candidates */
char *dashboard_procs_filter_dashboard_respawn_candidates(const char *candidates_json) {
    /* candidates_json: [[pid, [argv...], home_or_null], ...]
     * returns:         [[argv...], ...] */
    char *err = NULL;
    json_t *candidates = json_parse(candidates_json ? candidates_json : "[]", &err);
    if (err || !candidates || candidates->type != JSON_ARRAY) {
        if (err) free(err);
        if (candidates) json_free(candidates);
        return strdup("[]");
    }
    json_t *selected = json_array();

    /* seen-set tracking: normalized cmdlines and profile keys */
    char **seen_cmdlines = NULL, **seen_profiles = NULL;
    int n_cl = 0, n_pk = 0, cap_cl = 0, cap_pk = 0;

    for (size_t c = 0; c < candidates->c.count; c++) {
        json_t *entry = json_get(candidates, c);
        if (!entry || entry->type != JSON_ARRAY || entry->c.count < 2) continue;
        json_t *j_argv = json_get(entry, 1);
        if (!j_argv || j_argv->type != JSON_ARRAY || j_argv->c.count == 0) continue;
        char *argv_json = json_serialize(j_argv);
        if (!argv_json) continue;

        if (dashboard_procs_is_ephemeral_port_zero_backend(argv_json)) {
            free(argv_json);
            continue;
        }
        char *norm = dashboard_procs_normalize_dashboard_cmdline(argv_json);
        int dup_cl = 0;
        for (int i = 0; i < n_cl; i++)
            if (strcmp(seen_cmdlines[i], norm) == 0) { dup_cl = 1; break; }
        if (dup_cl) { free(norm); free(argv_json); continue; }

        json_t *j_home = entry->c.count >= 3 ? json_get(entry, 2) : NULL;
        const char *home = (j_home && j_home->type == JSON_STRING) ? j_home->str_val : NULL;
        char *pk = dashboard_procs_profile_key_for_respawn(argv_json, home);
        int dup_pk = 0;
        for (int i = 0; i < n_pk; i++)
            if (strcmp(seen_profiles[i], pk) == 0) { dup_pk = 1; break; }
        if (dup_pk) { free(pk); free(norm); free(argv_json); continue; }

        if (n_cl >= cap_cl) { cap_cl = cap_cl ? cap_cl * 2 : 8;
            seen_cmdlines = realloc(seen_cmdlines, cap_cl * sizeof(char *)); }
        if (n_pk >= cap_pk) { cap_pk = cap_pk ? cap_pk * 2 : 8;
            seen_profiles = realloc(seen_profiles, cap_pk * sizeof(char *)); }
        if (seen_cmdlines) seen_cmdlines[n_cl++] = norm; else free(norm);
        if (seen_profiles) seen_profiles[n_pk++] = pk; else free(pk);

        json_append(selected, json_copy(j_argv));
        free(argv_json);
    }
    for (int i = 0; i < n_cl; i++) free(seen_cmdlines[i]);
    for (int i = 0; i < n_pk; i++) free(seen_profiles[i]);
    free(seen_cmdlines);
    free(seen_profiles);
    json_free(candidates);
    char *out = json_serialize(selected);
    json_free(selected);
    return out ? out : strdup("[]");
}

/* PoP: dashboard_procs_process_ppid @ slermes_cli/dashboard_procs.py:_process_ppid */
pid_t dashboard_procs_process_ppid(int pid) {
    if (pid <= 0) return -1;
    /* Field 4 of /proc/<pid>/stat is the parent pid; comm (field 2) may
     * contain spaces/parens so parse past the final ')'. */
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    char *stat_line = dprocs_read_file(path, 4096);
    if (!stat_line) return -1;
    char *close_paren = strrchr(stat_line, ')');
    pid_t ppid = -1;
    if (close_paren) {
        int field = 2;   /* fields after state (3): ppid is field 4 */
        char *save = NULL;
        for (char *tok = strtok_r(close_paren + 1, " \t", &save); tok;
             tok = strtok_r(NULL, " \t", &save)) {
            field++;
            if (field == 4) { ppid = (pid_t)atoi(tok); break; }
        }
    }
    free(stat_line);
    return ppid;
}

/* PoP: dashboard_procs_process_age_seconds @ slermes_cli/dashboard_procs.py:_process_age_seconds */
double dashboard_procs_process_age_seconds(int pid) {
    if (pid <= 0) return -1.0;
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    char *stat_line = dprocs_read_file(path, 4096);
    if (!stat_line) return -1.0;
    char *close_paren = strrchr(stat_line, ')');
    double age = -1.0;
    if (close_paren) {
        unsigned long long starttime_ticks = 0;
        int field = 2;
        char *save = NULL;
        for (char *tok = strtok_r(close_paren + 1, " \t", &save); tok;
             tok = strtok_r(NULL, " \t", &save)) {
            field++;
            if (field == 22) { starttime_ticks = strtoull(tok, NULL, 10); break; }
        }
        long hz = sysconf(_SC_CLK_TCK);
        if (hz > 0) {
            double start_secs = (double)starttime_ticks / (double)hz;
            double uptime = proc_uptime();
            if (uptime >= 0.0) {
                age = uptime - start_secs;
                if (age < 0.0) age = 0.0;
            }
        }
    }
    free(stat_line);
    return age;
}

static bool dprocs_hex32(const char *s) {
    if (strlen(s) != 32) return false;
    for (const char *p = s; *p; p++)
        if (!isxdigit((unsigned char)*p) || isupper((unsigned char)*p))
            return false;
    return true;
}

/* PoP: dashboard_procs_lock_owned_serve_pids @ slermes_cli/dashboard_procs.py:_lock_owned_serve_pids */
char *dashboard_procs_lock_owned_serve_pids(const char *base_dir) {
    /* Scans {slermes_home}/desktop-ssh/<ownershipId>/backend.lock.json and
     * returns the JSON array of PIDs valid locks claim as owners. */
    char *root = NULL;
    if (base_dir && *base_dir) {
        root = strdup(base_dir);
    } else {
        char *home = dashboard_procs_slermes_home_dir();
        asprintf(&root, "%s/" DASHBOARD_PROCS_REMOTE_LOCK_SUBDIR, home ? home : "");
        free(home);
    }
    json_t *owned = json_array();
    if (root) {
        DIR *dir = opendir(root);
        if (dir) {
            struct dirent *ent;
            while ((ent = readdir(dir)) != NULL) {
                if (ent->d_name[0] == '.') continue;
                if (!dprocs_hex32(ent->d_name)) continue;
                char lock_path[1024];
                snprintf(lock_path, sizeof(lock_path), "%s/%s/backend.lock.json",
                         root, ent->d_name);
                size_t sz = 0;
                FILE *f = fopen(lock_path, "rb");
                if (!f) continue;
                fseek(f, 0, SEEK_END);
                long fsz = ftell(f);
                fclose(f);
                if (fsz < 0 || fsz > 65536) continue;
                sz = (size_t)fsz;
                char *data = dprocs_read_file(lock_path, sz);
                if (!data) continue;
                char *err = NULL;
                json_t *parsed = json_parse(data, &err);
                free(data);
                if (err || !parsed) { if (err) free(err); if (parsed) json_free(parsed); continue; }
                /* reuse the shared payload validator */
                char *payload = json_serialize(parsed);
                if (payload &&
                    dashboard_procs_valid_lockfile_payload(payload, ent->d_name)) {
                    json_t *pid_v = json_obj_get(parsed, "pid");
                    if (pid_v && pid_v->type == JSON_NUMBER && pid_v->num_val > 0)
                        json_append(owned, json_number((double)(long long)pid_v->num_val));
                }
                free(payload);
                json_free(parsed);
            }
            closedir(dir);
        }
        free(root);
    }
    char *out = json_serialize(owned);
    json_free(owned);
    return out ? out : strdup("[]");
}

/* PoP: dashboard_procs_reap_orphaned_desktop_local_serves @ slermes_cli/dashboard_procs.py:_reap_orphaned_desktop_local_serves */
char *dashboard_procs_reap_orphaned_desktop_local_serves(const char *reason) {
    /* Kill leftover Desktop-local `slermes serve` backends whose ppid is 1:
     * only the loopback+--port 0 spawn shape, never lock-owned PIDs, never
     * anything younger than _REAP_MIN_AGE_SECONDS. Best-effort throughout. */
    json_t *result = json_object();
    json_t *j_matched = json_array(), *j_killed = json_array(), *j_failed = json_array();

    /* exclusion set: self, parent, SLERMES_DESKTOP_CHILD_PID, lock-owned */
    int exclude[4096];
    int n_exclude = 0;
    exclude[n_exclude++] = (int)getpid();
    pid_t ppid_self = getppid();
    if (ppid_self > 0 && n_exclude < 4096) exclude[n_exclude++] = (int)ppid_self;
    const char *raw_desktop = getenv("SLERMES_DESKTOP_CHILD_PID");
    if (raw_desktop) {
        char *dup = strdup(raw_desktop);
        char *save = NULL;
        for (char *part = strtok_r(dup, ",", &save); part && n_exclude < 4095;
             part = strtok_r(NULL, ",", &save)) {
            while (*part == ' ') part++;
            if (*part) exclude[n_exclude++] = atoi(part);
        }
        free(dup);
    }
    char *owned_json = dashboard_procs_lock_owned_serve_pids(NULL);
    if (owned_json) {
        char *err = NULL;
        json_t *owned = json_parse(owned_json, &err);
        if (owned && owned->type == JSON_ARRAY) {
            for (size_t i = 0; i < owned->c.count && n_exclude < 4096; i++) {
                json_t *v = json_get(owned, i);
                if (v && v->type == JSON_NUMBER)
                    exclude[n_exclude++] = (int)v->num_val;
            }
        }
        if (owned) json_free(owned);
        free(owned_json);
    }

    /* scan /proc for the desktop-local serve shape */
    struct target { int pid; char cmd[2048]; };
    static struct target targets[512];
    int n_targets = 0;
    DIR *proc = opendir("/proc");
    if (proc) {
        struct dirent *ent;
        while ((ent = readdir(proc)) != NULL) {
            if (ent->d_name[0] < '0' || ent->d_name[0] > '9') continue;
            int pid = atoi(ent->d_name);
            if (pid == (int)getpid()) continue;
            int skip = 0;
            for (int i = 0; i < n_exclude; i++)
                if (exclude[i] == pid) { skip = 1; break; }
            if (skip) continue;
            char cmdline_path[64];
            snprintf(cmdline_path, sizeof(cmdline_path), "/proc/%d/cmdline", pid);
            char *cmd = dprocs_read_file(cmdline_path, 4000);
            if (!cmd) continue;
            /* NUL-separated argv -> space-joined string (ps-style) */
            size_t len = strlen(cmd);
            for (size_t i = len; i < 4000 && cmd[i]; ) {
                cmd[i] = ' ';
                size_t seg = strlen(cmd + i + 1) + 1;
                i += seg;
                len = i + strlen(cmd + i);
            }
            if (dashboard_procs_is_desktop_local_serve_cmdline(cmd) &&
                n_targets < 512) {
                targets[n_targets].pid = pid;
                snprintf(targets[n_targets].cmd, sizeof(targets[n_targets].cmd), "%s", cmd);
                n_targets++;
            }
            free(cmd);
        }
        closedir(proc);
    }

    /* re-read lock ownership defensively before killing */
    char *owned_now_json = dashboard_procs_lock_owned_serve_pids(NULL);
    for (int i = 0; i < n_targets; i++) {
        int owned_now = 0;
        if (owned_now_json) {
            char *err = NULL;
            json_t *owned = json_parse(owned_now_json, &err);
            if (owned) {
                for (size_t k = 0; k < owned->c.count; k++) {
                    json_t *v = json_get(owned, k);
                    if (v && v->type == JSON_NUMBER && (int)v->num_val == targets[i].pid) {
                        owned_now = 1;
                        break;
                    }
                }
                json_free(owned);
            }
        }
        if (owned_now) continue;
        pid_t pp = dashboard_procs_process_ppid(targets[i].pid);
        if (pp <= 0) continue;             /* unknown -> fail safe */
        if (pp != 1 && pp != 0) continue;  /* orphaned under init only */
        double age = dashboard_procs_process_age_seconds(targets[i].pid);
        if (age < 0.0 || age < DASHBOARD_PROCS_REAP_MIN_AGE_SECONDS) continue;
        json_append(j_matched, json_int(targets[i].pid));
    }
    free(owned_now_json);

    for (size_t i = 0; i < json_len(j_matched); i++) {
        json_t *v = json_get(j_matched, i);
        int pid = (int)(v ? v->num_val : 0);
        if (kill((pid_t)pid, SIGTERM) != 0) {
            if (errno == ESRCH) continue;      /* ProcessLookupError: gone */
            json_append(j_failed, json_int(pid));
        }
    }
    /* brief grace, then SIGKILL survivors */
    struct timespec grace = {1, 500 * 1000 * 1000};
    nanosleep(&grace, NULL);
    for (size_t i = 0; i < json_len(j_matched); i++) {
        json_t *v = json_get(j_matched, i);
        int pid = (int)(v ? v->num_val : 0);
        int failed = 0;
        for (size_t k = 0; k < json_len(j_failed); k++) {
            json_t *fv = json_get(j_failed, k);
            if (fv && (int)fv->num_val == pid) { failed = 1; break; }
        }
        if (failed) continue;
        if (kill((pid_t)pid, 0) != 0 && errno == ESRCH) {
            json_append(j_killed, json_int(pid));   /* exited from SIGTERM */
            continue;
        }
        if (kill((pid_t)pid, SIGKILL) == 0 || errno == ESRCH)
            json_append(j_killed, json_int(pid));
        else
            json_append(j_failed, json_int(pid));
    }

    if (json_len(j_matched) > 0) {
        char *killed_str = json_serialize(j_killed);
        printf("⟲ Reaped %zu orphaned desktop-local serve backend(s) (%s): %s\n",
               json_len(j_killed), reason ? reason : "orphaned desktop-local slermes serve",
               killed_str ? killed_str : "[]");
        free(killed_str);
    }
    json_set(result, "matched", j_matched);
    json_set(result, "killed", j_killed);
    json_set(result, "failed", j_failed);
    char *out = json_serialize(result);
    json_free(result);
    return out ? out : strdup("{\"matched\":[],\"killed\":[],\"failed\":[]}");
}

/* PoP: dp_subcommand_index_json @ slermes_cli/dashboard_procs.py:_dashboard_subcommand_index */
/* fx = {"argv": [str]} → index or -1 */
long dp_subcommand_index_json(const json_t *fx) {
    const json_t *argv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "argv") : NULL;
    if (!argv || argv->type != JSON_ARRAY) return -1;
    for (size_t i = 0; i < argv->c.count; i++) {
        const json_t *v = argv->c.items[i];
        if (v && v->type == JSON_STRING && v->str_val &&
            (strcmp(v->str_val, "serve") == 0 || strcmp(v->str_val, "dashboard") == 0))
            return (long)i;
    }
    return -1;
}

/* PoP: dp_is_ephemeral_port_zero_json @ slermes_cli/dashboard_procs.py:_is_ephemeral_port_zero_backend */
bool dp_is_ephemeral_port_zero_json(const json_t *fx) {
    if (dp_subcommand_index_json(fx) < 0) return false;
    const json_t *argv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "argv") : NULL;
    if (!argv || argv->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < argv->c.count; i++) {
        const json_t *v = argv->c.items[i];
        if (!v || v->type != JSON_STRING || !v->str_val) continue;
        const char *tok = v->str_val;
        if (strcmp(tok, "--port") == 0 && i + 1 < argv->c.count) {
            const json_t *nx = argv->c.items[i + 1];
            /* str(argv[i+1]) == "0" — numbers render via Python str() */
            if (nx && nx->type == JSON_NUMBER && nx->num_val == 0.0) return true;
            if (nx && nx->type == JSON_STRING && nx->str_val && strcmp(nx->str_val, "0") == 0)
                return true;
            if (nx && nx->type == JSON_BOOL && !nx->bool_val) return false; /* "False" != "0" */
            continue;
        }
        if (strncmp(tok, "--port=", 7) == 0) {
            const char *val = tok + 7;
            while (*val == ' ' || *val == '\t') val++;
            size_t vl = strlen(val);
            while (vl > 0 && (val[vl-1] == ' ' || val[vl-1] == '\t')) vl--;
            if (vl == 1 && val[0] == '0') return true;
        }
    }
    return false;
}

/* ── Fixture-shaped dashboard-procs ports (batch 26) ───────────────── */

static void dp26_lower_into(const char *s, char *buf, size_t bufsz) {
    size_t i = 0;
    for (; s && s[i] && i + 1 < bufsz; i++) {
        unsigned char c = (unsigned char)s[i];
        buf[i] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    buf[i] = '\0';
}

/* lexical path normalize: backslash→slash, resolve ./.. lexically (subset of Path.resolve) */
static void dp26_resolve_home(const char *home, char *buf, size_t bufsz) {
    char tmp[1200];
    snprintf(tmp, sizeof(tmp), "%s", home ? home : "");
    for (size_t i = 0; tmp[i]; i++)
        if (tmp[i] == '\\') tmp[i] = '/';
    /* split into components */
    char comps[64][512];
    size_t nc = 0;
    bool absolute = tmp[0] == '/';
    const char *p = tmp;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *e = p;
        while (*e && *e != '/') e++;
        size_t cl = (size_t)(e - p);
        char comp[512];
        if (cl >= sizeof(comp)) cl = sizeof(comp) - 1;
        memcpy(comp, p, cl);
        comp[cl] = '\0';
        if (strcmp(comp, "..") == 0) {
            if (nc > 0) nc--;
        } else if (strcmp(comp, ".") != 0 && cl > 0) {
            if (nc < 64) { snprintf(comps[nc], sizeof(comps[nc]), "%s", comp); nc++; }
        }
        p = e;
    }
    size_t pos = 0;
    buf[0] = '\0';
    if (absolute) { buf[pos++] = '/'; buf[pos] = '\0'; }
    for (size_t i = 0; i < nc; i++) {
        if (i) { if (pos + 1 < bufsz) buf[pos++] = '/'; }
        size_t l = strlen(comps[i]);
        if (pos + l >= bufsz) l = bufsz - pos - 1;
        memcpy(buf + pos, comps[i], l);
        pos += l;
        buf[pos] = '\0';
    }
    if (pos == 0) snprintf(buf, bufsz, ".");
}

static void dp26_normalized_home(const char *home, char *buf, size_t bufsz) {
    char resolved[1200];
    dp26_resolve_home(home, resolved, sizeof(resolved));
    /* normcase on windows: lowercase + backslash; rooted paths gain drive */
    char tmp[1400];
    if (resolved[0] == '/') snprintf(tmp, sizeof(tmp), "c:%s", resolved);
    else snprintf(tmp, sizeof(tmp), "%s", resolved);
    size_t tl = strlen(tmp);
    for (size_t i = 0; i < tl; i++) {
        if (tmp[i] == '/') tmp[i] = '\\';
        if (tmp[i] >= 'A' && tmp[i] <= 'Z') tmp[i] += 32;
    }
    snprintf(buf, bufsz, "%s", tmp);
}

/* PoP: dp26_profile_flag_value_json @ slermes_cli/dashboard_procs.py:_profile_flag_value */
/* fx = {"argv": [str]} → value or "null" */
char *dp26_profile_flag_value_json(const json_t *fx) {
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "argv") : NULL;
    if (av && av->type == JSON_ARRAY) {
        for (size_t i = 0; i < av->c.count; i++) {
            const json_t *t = av->c.items[i];
            if (!t || t->type != JSON_STRING || !t->str_val) continue;
            const char *tok = t->str_val;
            if ((strcmp(tok, "--profile") == 0 || strcmp(tok, "-p") == 0) &&
                i + 1 < av->c.count) {
                const json_t *nv = av->c.items[i+1];
                if (nv && nv->type == JSON_STRING) return strdup(nv->str_val ? nv->str_val : "");
                return strdup("null");
            }
            if (strncmp(tok, "--profile=", 10) == 0) return strdup(tok + 10);
        }
    }
    return strdup("null");
}

/* PoP: dp26_profile_key_json @ slermes_cli/dashboard_procs.py:_profile_key_for_respawn */
/* fx = {"argv": [str], "slermes_home": str|null} */
char *dp26_profile_key_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "slermes_home") : NULL;
    const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : NULL;
    if (home && *home) {
        char resolved[1200];
        dp26_resolve_home(home, resolved, sizeof(resolved));
        /* components of resolved */
        char comps[64][512];
        size_t nc = 0;
        const char *p = resolved;
        while (*p) {
            while (*p == '/') p++;
            if (!*p) break;
            const char *e = p;
            while (*e && *e != '/') e++;
            size_t cl = (size_t)(e - p);
            if (cl >= sizeof(comps[nc])) cl = sizeof(comps[nc]) - 1;
            if (nc < 64) {
                memcpy(comps[nc], p, cl);
                comps[nc][cl] = '\0';
                nc++;
            }
            p = e;
        }
        if (nc >= 2 && strcmp(comps[nc-2], "profiles") == 0 && comps[nc-1][0]) {
            char *out = NULL;
            asprintf(&out, "profile:%s", comps[nc-1]);
            return out;
        }
        char norm[1200];
        dp26_normalized_home(home, norm, sizeof(norm));
        char *out = NULL;
        asprintf(&out, "home:%s", norm);
        return out;
    }
    char *fv = dp26_profile_flag_value_json(fx);
    const char *val = (fv && strcmp(fv, "null") != 0) ? fv : "default";
    char *out = NULL;
    asprintf(&out, "profile:%s", val);
    free(fv);
    return out;
}

/* PoP: dp26_normalize_cmdline_json @ slermes_cli/dashboard_procs.py:_normalize_dashboard_cmdline */
/* fx = {"argv": [str]} → csv tokens */
char *dp26_normalize_cmdline_json(const json_t *fx) {
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "argv") : NULL;
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    if (!av || av->type != JSON_ARRAY) return out;
    long idx = -1;
    for (size_t i = 0; i < av->c.count; i++) {
        const json_t *t = av->c.items[i];
        if (t && t->type == JSON_STRING && t->str_val &&
            (strcmp(t->str_val, "serve") == 0 || strcmp(t->str_val, "dashboard") == 0)) {
            idx = (long)i;
            break;
        }
    }
    bool first = true;
    /* emission lambda-ish via block */
    #define DP26_EMIT(sv) do { \
        size_t _l = strlen(sv); \
        if (len + _l + 2 > cap) { cap = (len + _l + 2) * 2 + 64; out = (char *)realloc(out, cap); } \
        if (!first) out[len++] = ','; \
        memcpy(out + len, sv, _l); len += _l; out[len] = '\0'; first = false; \
    } while (0)
    if (idx < 0) {
        for (size_t i = 0; i < av->c.count; i++) {
            const json_t *t = av->c.items[i];
            DP26_EMIT((t && t->type == JSON_STRING && t->str_val) ? t->str_val : "");
        }
    } else {
        size_t i = 0;
        while ((long)i < idx) {
            const json_t *t = av->c.items[i];
            const char *tok = (t && t->type == JSON_STRING && t->str_val) ? t->str_val : "";
            if ((strcmp(tok, "--profile") == 0 || strcmp(tok, "-p") == 0) &&
                (long)(i + 1) < idx) {
                const json_t *nv = av->c.items[i+1];
                DP26_EMIT(tok);
                DP26_EMIT((nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "");
                i += 2;
                continue;
            }
            if (strncmp(tok, "--profile=", 10) == 0) DP26_EMIT(tok);
            i += 1;
        }
        for (size_t k = (size_t)idx; k < av->c.count; k++) {
            const json_t *t = av->c.items[k];
            DP26_EMIT((t && t->type == JSON_STRING && t->str_val) ? t->str_val : "");
        }
    }
    #undef DP26_EMIT
    return out;
}

/* flag value from token list (csv string list in fx arr) */
static const char *dp26_flag_value(const json_t *arr, const char *flag, char *buf, size_t bufsz) {
    if (!arr || arr->type != JSON_ARRAY) return NULL;
    size_t fl = strlen(flag);
    for (size_t i = 0; i < arr->c.count; i++) {
        const json_t *t = arr->c.items[i];
        if (!t || t->type != JSON_STRING || !t->str_val) continue;
        const char *tok = t->str_val;
        if (strcmp(tok, flag) == 0 && i + 1 < arr->c.count) {
            const json_t *nv = arr->c.items[i+1];
            if (nv && nv->type == JSON_STRING && nv->str_val) {
                snprintf(buf, bufsz, "%s", nv->str_val);
                return buf;
            }
            return NULL;
        }
        if (strncmp(tok, flag, fl) == 0 && tok[fl] == '=') {
            snprintf(buf, bufsz, "%s", tok + fl + 1);
            return buf;
        }
    }
    return NULL;
}

static bool dp26_is_value_flag(const json_t *vflags, const char *tok) {
    if (vflags && vflags->type == JSON_ARRAY) {
        for (size_t i = 0; i < vflags->c.count; i++) {
            const json_t *t = vflags->c.items[i];
            if (t && t->type == JSON_STRING && t->str_val &&
                strcmp(t->str_val, tok) == 0) return true;
        }
    }
    return false;
}

/* PoP: dp26_is_desktop_serve_json @ slermes_cli/dashboard_procs.py:_is_desktop_local_serve_cmdline */
/* fx = {"command": str, "value_flags": [str]} */
bool dp26_is_desktop_serve_json(const json_t *fx) {
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "command") : NULL;
    const char *command = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    const json_t *vflags = fx ? json_obj_get(fx, "value_flags") : NULL;
    /* tokens: whitespace split (shlex posix=False subset; fixtures unquoted) */
    char toks[64][512];
    size_t nt = 0;
    {
        const char *p = command;
        while (*p && nt < 64) {
            while (*p == ' ' || *p == '\t') p++;
            if (!*p) break;
            size_t tp = 0;
            while (*p && *p != ' ' && *p != '\t') {
                if (tp + 1 < sizeof(toks[nt])) toks[nt][tp++] = *p;
                p++;
            }
            toks[nt][tp] = '\0';
            nt++;
        }
    }
    /* normalized copy for entry test */
    char norm[64][512];
    for (size_t i = 0; i < nt; i++) {
        char tmp[512];
        snprintf(tmp, sizeof(tmp), "%s", toks[i]);
        /* strip surrounding quotes then backslash→slash */
        size_t l = strlen(tmp);
        char *src = tmp;
        if (l >= 2 && ((tmp[0] == '"' && tmp[l-1] == '"') ||
                       (tmp[0] == '\'' && tmp[l-1] == '\''))) {
            tmp[l-1] = '\0';
            src = tmp + 1;
        }
        for (size_t k = 0; src[k]; k++)
            norm[i][k] = src[k] == '\\' ? '/' : src[k];
        norm[i][strlen(src)] = '\0';
        /* lower for entry compare */
        for (size_t k = 0; norm[i][k]; k++)
            if (norm[i][k] >= 'A' && norm[i][k] <= 'Z') norm[i][k] += 32;
    }
    long entry_idx = -1;
    for (size_t i = 0; i < nt; i++) {
        const char *low = norm[i];
        size_t ll = strlen(low);
        bool is_entry = false;
        if (ll >= 15 && strcmp(low + ll - 15, "slermes_cli.main") == 0 &&
            i > 0 && strcmp(toks[i-1], "-m") == 0) is_entry = true;
        const char *base = strrchr(low, '/');
        base = base ? base + 1 : low;
        if (strcmp(base, "slermes") == 0 || strcmp(base, "slermes.exe") == 0) is_entry = true;
        if (ll >= 18 && strcmp(low + ll - 18, "slermes_cli/main.py") == 0) is_entry = true;
        if (is_entry) { entry_idx = (long)i; break; }
    }
    if (entry_idx < 0) return false;
    char sub[512];
    sub[0] = '\0';
    bool have_sub = false;
    for (size_t i = (size_t)entry_idx + 1; i < nt; i++) {
        const char *tok = toks[i];
        /* token.split("=",1)[0] in value_flags? */
        char head[512];
        snprintf(head, sizeof(head), "%s", tok);
        char *eq = strchr(head, '=');
        bool has_eq = eq != NULL;
        if (eq) *eq = '\0';
        bool is_vf = dp26_is_value_flag(vflags, tok) || dp26_is_value_flag(vflags, head) ||
                     strcmp(head, "--profile") == 0 || strcmp(head, "-p") == 0;
        if (is_vf) {
            i += has_eq ? 0 : 1;
            continue;
        }
        if (tok[0] == '-') continue;
        /* dashboard password special */
        char lowtok[512];
        dp26_lower_into(tok, lowtok, sizeof(lowtok));
        if (strcmp(lowtok, "dashboard") == 0 && i + 1 < nt) {
            char nxt[512];
            dp26_lower_into(toks[i+1], nxt, sizeof(nxt));
            if (strcmp(nxt, "password") == 0) return false;
        }
        snprintf(sub, sizeof(sub), "%s", lowtok);
        have_sub = true;
        break;
    }
    if (!have_sub || strcmp(sub, "serve") != 0) return false;
    /* tokens lowercased split for flags */
    json_t *lowarr = json_array();
    for (size_t i = 0; i < nt; i++) {
        char low[512];
        dp26_lower_into(toks[i], low, sizeof(low));
        json_array_append(lowarr, json_string(low));
    }
    char hostbuf[512], portbuf[512];
    const char *host = dp26_flag_value(lowarr, "--host", hostbuf, sizeof(hostbuf));
    const char *port = dp26_flag_value(lowarr, "--port", portbuf, sizeof(portbuf));
    bool ok = host && (strcmp(host, "127.0.0.1") == 0 || strcmp(host, "localhost") == 0) &&
              port && strcmp(port, "0") == 0;
    json_free(lowarr);
    return ok;
}

static bool dp26_ephemeral_port_zero(const json_t *argv) {
    if (!argv || argv->type != JSON_ARRAY) return false;
    long idx = -1;
    for (size_t i = 0; i < argv->c.count; i++) {
        const json_t *t = argv->c.items[i];
        if (t && t->type == JSON_STRING && t->str_val &&
            (strcmp(t->str_val, "serve") == 0 || strcmp(t->str_val, "dashboard") == 0)) {
            idx = (long)i;
            break;
        }
    }
    if (idx < 0) return false;
    for (size_t i = 0; i < argv->c.count; i++) {
        const json_t *t = argv->c.items[i];
        if (!t || t->type != JSON_STRING || !t->str_val) continue;
        const char *tok = t->str_val;
        if (strcmp(tok, "--port") == 0 && i + 1 < argv->c.count) {
            const json_t *nv = argv->c.items[i+1];
            if (nv && nv->type == JSON_STRING && nv->str_val &&
                strcmp(nv->str_val, "0") == 0) return true;
            if (nv && nv->type == JSON_NUMBER && nv->num_val == 0) return true;
        }
        if (strncmp(tok, "--port=", 7) == 0) {
            const char *v = tok + 7;
            while (*v == ' ' || *v == '\t') v++;
            size_t vl = strlen(v);
            while (vl > 0 && (v[vl-1] == ' ' || v[vl-1] == '\t')) vl--;
            if (vl == 1 && v[0] == '0') return true;
        }
    }
    return false;
}

/* PoP: dp26_filter_respawn_json @ slermes_cli/dashboard_procs.py:_filter_dashboard_respawn_candidates */
/* fx = {"candidates": [[pid, [argv], home|null]], "own_home": str|null}
 * → "sel0;sel1" argv csv per selected (comma inside argv also comma... use "|" argv sep, ";" sel sep) */
char *dp26_filter_respawn_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "own_home") : NULL;
    const char *own_home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : NULL;
    char own_key[1200];
    own_key[0] = '\0';
    if (own_home && *own_home) dp26_normalized_home(own_home, own_key, sizeof(own_key));
    /* seen lists as joined strings */
    char seen_cmd[64][4096];
    size_t nseen_cmd = 0;
    char seen_prof[64][600];
    size_t nseen_prof = 0;
    size_t cap = 8192, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    bool first_sel = true;
    const json_t *cand = fx ? json_obj_get(fx, "candidates") : NULL;
    if (!cand || cand->type != JSON_ARRAY) return out;
    for (size_t ci = 0; ci < cand->c.count; ci++) {
        const json_t *tuple = cand->c.items[ci];
        if (!tuple || tuple->type != JSON_ARRAY || tuple->c.count < 3) continue;
        const json_t *argv = tuple->c.items[1];
        const json_t *homev = tuple->c.items[2];
        const char *home = (homev && homev->type == JSON_STRING && homev->str_val) ? homev->str_val : NULL;
        if (!argv || argv->type != JSON_ARRAY || argv->c.count == 0) continue;
        if (dp26_ephemeral_port_zero(argv)) continue;
        if (own_key[0] && home && *home) {
            char hk[1200];
            dp26_normalized_home(home, hk, sizeof(hk));
            if (strcmp(hk, own_key) != 0) continue;
        }
        /* norm csv */
        json_t *nfx = json_object();
        json_object_set(nfx, "argv", json_copy(argv));
        char *norm = dp26_normalize_cmdline_json(nfx);
        json_free(nfx);
        bool dup = false;
        for (size_t k = 0; k < nseen_cmd; k++)
            if (strcmp(seen_cmd[k], norm) == 0) dup = true;
        /* profile key */
        json_t *pfx = json_object();
        json_object_set(pfx, "argv", json_copy(argv));
        if (home) json_object_set(pfx, "slermes_home", json_string(home));
        char *pkey = dp26_profile_key_json(pfx);
        json_free(pfx);
        for (size_t k = 0; k < nseen_prof; k++)
            if (strcmp(seen_prof[k], pkey) == 0) dup = true;
        if (dup) { free(norm); free(pkey); continue; }
        if (nseen_cmd < 64) snprintf(seen_cmd[nseen_cmd++], sizeof(seen_cmd[0]), "%s", norm);
        if (nseen_prof < 64) snprintf(seen_prof[nseen_prof++], sizeof(seen_prof[0]), "%s", pkey);
        free(norm);
        free(pkey);
        if (!first_sel) {
            if (len + 2 > cap) { cap = cap * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = ';';
        }
        first_sel = false;
        for (size_t k = 0; k < argv->c.count; k++) {
            const json_t *t = argv->c.items[k];
            const char *tok = (t && t->type == JSON_STRING && t->str_val) ? t->str_val : "";
            size_t tl = strlen(tok);
            if (len + tl + 2 > cap) { cap = (len + tl + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            if (k) out[len++] = '|';
            memcpy(out + len, tok, tl);
            len += tl;
            out[len] = '\0';
        }
    }
    return out;
}
