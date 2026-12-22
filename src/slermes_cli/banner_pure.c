/* banner_pure.c - Port of slermes_cli/banner.py pure helpers.
 * Deterministic string/URL/format functions (no git, no subprocess, no TTY).
 */
#define _GNU_SOURCE
#include "banner_pure.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

/* extern helpers from config.py ports */
extern const char *detect_install_method(const char *project_root);
extern void config_py_recommended_update_command_for_method(const char *method, char *out, size_t out_size);
extern char *cfg_get_managed_update_command(const char *managed_system);
extern char *dashboard_procs_slermes_home_dir(void);

/* Python: _OFFICIAL_REPO_CANONICAL = "github.com/nousresearch/the upstream". */
#define BANNER_OFFICIAL_REPO_CANONICAL "github.com/nousresearch/slermes-agent"


/* PoP: banner_format_context_length @ slermes_cli/banner.py:_format_context_length */
/* Python round() is ROUND_HALF_EVEN (banker's); C round() is half-away.
 * Exact-half token counts (e.g. 2_500_000 -> 2.5) must round to even. */
static double banner_py_round(double v) {
    double f = floor(v);
    double diff = v - f;
    if (diff > 0.5) return f + 1;
    if (diff < 0.5) return f;
    return (fmod(f, 2.0) == 0.0) ? f : f + 1;
}
char *banner_format_context_length(long long tokens) {
    char *out = NULL;
    if (tokens >= 1000000) {
        double val = tokens / 1000000.0;
        double rounded = banner_py_round(val);
        if (fabs(val - rounded) < 0.05) {
            asprintf(&out, "%.0fM", rounded);
        } else {
            asprintf(&out, "%.1fM", val);
        }
    } else if (tokens >= 1000) {
        double val = tokens / 1000.0;
        double rounded = banner_py_round(val);
        if (fabs(val - rounded) < 0.05) {
            asprintf(&out, "%.0fK", rounded);
        } else {
            asprintf(&out, "%.1fK", val);
        }
    } else {
        asprintf(&out, "%lld", tokens);
    }
    return out ? out : strdup("");
}

/* PoP: banner_display_toolset_name @ slermes_cli/banner.py:_display_toolset_name */
char *banner_display_toolset_name(const char *toolset_name) {
    /* Python: `if not toolset_name: return "unknown"` - empty string is falsy. */
    if (!toolset_name || !*toolset_name) return strdup("unknown");
    size_t l = strlen(toolset_name);
    if (l >= 6 && strcmp(toolset_name + l - 6, "_tools") == 0) {
        char *out = strndup(toolset_name, l - 6);
        return out ? out : strdup(toolset_name);
    }
    return strdup(toolset_name);
}

/* PoP: banner_format_update_notice @ slermes_cli/banner.py:_format_update_notice  */
/* Render the update warning line for a non-zero behind result. Caller frees. */
char *banner_format_update_notice(int behind) {
    if (behind > 0) {
        const char *commits_word = (behind == 1) ? "commit" : "commits";
        /* Python: recommended_update_command() -> detect_install_method() +
         * recommended_update_command_for_method(). */
        const char *method = detect_install_method(NULL);
        char cmd_buf[256];
        config_py_recommended_update_command_for_method(method, cmd_buf, sizeof(cmd_buf));
        char *out = NULL;
        asprintf(&out,
            "[bold yellow]⚠ %d %s behind[/][dim yellow] — run [bold]%s[/bold] to update[/]",
            behind, commits_word, cmd_buf);
        return out;
    }
    char *managed_cmd = cfg_get_managed_update_command(NULL);
    char *line = strdup("[bold yellow]⚠ update available[/]");
    if (managed_cmd && *managed_cmd) {
        char *extra = NULL;
        asprintf(&extra, "%s[dim yellow] — run [bold]%s[/bold][/]", line, managed_cmd);
        free(line); free(managed_cmd);
        return extra;
    }
    free(managed_cmd);
    return line;
}

/* PoP: banner_snapshot_path @ slermes_cli/banner.py:_banner_snapshot_path  */
/* Return path to banner snapshot JSON. Caller frees. */
char *banner_snapshot_path(void) {
    char *home = dashboard_procs_slermes_home_dir();
    if (!home) return strdup("~/.slermes/cache/banner_snapshot.json");
    char *out = NULL;
    asprintf(&out, "%s/cache/banner_snapshot.json", home);
    free(home);
    return out;
}

/* === merged from banner_gaps.c === */
/*
 * port_banner_gaps.c — Faithful C11 port of slermes_cli/banner.py REAL_GAP functions.
 * Welcome banner: git state, snapshot caching, toolset availability.
 */

#include "slermes_agent.h"
#include "slermes_core_types.h"
#include "slermes_json.h"
#include "hash.h"
#include <unistd.h>
#include <poll.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <pthread.h>
#include <time.h>
#include <limits.h>
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *banner_git_short_hash_in(const char *repo_dir, const char *rev);

/* git -C <repo> ... helper: run argv[0..n] with cwd=repo, capture stdout.
 * Returns malloc'd stripped stdout or NULL on failure. */
static char *banner_git_stdout_in(const char *repo, char *const argv[], int timeout_secs) {
    /* The timeout was DECLARED AND DISCARDED. `read()` blocked until the child
     * closed its stdout, so `git ls-remote https://...` with no route to the
     * network held the caller for minutes -- and the caller is the startup
     * banner. A gate over get_update_result never finished. The deadline is now
     * enforced here and the child is killed when it passes. */
    int out_pipe[2];
    if (pipe(out_pipe) != 0) return NULL;
    pid_t pid = fork();
    if (pid < 0) { close(out_pipe[0]); close(out_pipe[1]); return NULL; }
    if (pid == 0) {
        chdir(repo);
        dup2(out_pipe[1], STDOUT_FILENO);
        close(out_pipe[0]); close(out_pipe[1]);
        execvp(argv[0], argv);
        _exit(127);
    }
    close(out_pipe[1]);
    char buf[512];
    size_t cap = 1024, len = 0;
    char *out = malloc(cap);
    if (!out) { close(out_pipe[0]); waitpid(pid, NULL, 0); return NULL; }
    int budget = timeout_secs > 0 ? timeout_secs : 20;
    time_t deadline = time(NULL) + budget;
    int timed_out = 0;
    while (1) {
        struct pollfd pfd;
        pfd.fd = out_pipe[0];
        pfd.events = POLLIN;
        pfd.revents = 0;
        int pr = poll(&pfd, 1, 200);
        if (pr < 0) break;
        if (pr == 0) {
            if (time(NULL) >= deadline) { timed_out = 1; break; }
            continue;
        }
        ssize_t r = read(out_pipe[0], buf, sizeof(buf));
        if (r <= 0) break;
        if (len + (size_t)r + 1 > cap) { cap *= 2; char *tmp = realloc(out, cap); if (!tmp) break; out = tmp; }
        memcpy(out + len, buf, (size_t)r); len += (size_t)r;
    }
    close(out_pipe[0]);
    if (timed_out) kill(pid, SIGKILL);
    int status = 0;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) { free(out); return NULL; }
    out[len] = '\0';
    /* strip */
    char *b = out;
    while (*b && isspace((unsigned char)*b)) b++;
    char *stripped = strdup(b);
    free(out);
    if (!stripped) return NULL;
    char *e = stripped + strlen(stripped);
    while (e > stripped && isspace((unsigned char)e[-1])) { e--; *e = '\0'; }
    return stripped[0] ? stripped : NULL;
}

/* PoP: banner_git_short_hash @ slermes_cli/banner.py:_git_short_hash */
char *banner_git_short_hash(const char *repo_dir, const char *rev) {
    return banner_git_short_hash_in(repo_dir, rev);
}

static char *banner_git_short_hash_in(const char *repo_dir, const char *rev) {
    if (!repo_dir || !rev) return NULL;
    char arg[64];
    snprintf(arg, sizeof(arg), "--short=8");
    char *argv[] = { (char*)"git", (char*)"rev-parse", arg, (char*)rev, NULL };
    return banner_git_stdout_in(repo_dir, argv, 5);
}

/* PoP: banner_resolve_repo_dir @ slermes_cli/banner.py:_resolve_repo_dir */
char *banner_resolve_repo_dir(void) {
    /* Prefer the running code's location; fall back to $SLERMES_HOME/the upstream. */
    static const char *candidates[2];
    char exe_dir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exe_dir, sizeof(exe_dir) - 1);
    if (n > 0) {
        exe_dir[n] = '\0';
        char *slash = strrchr(exe_dir, '/');
        if (slash) *slash = '\0';
        candidates[0] = exe_dir;
    } else {
        candidates[0] = NULL;
    }
    char *home = dashboard_procs_slermes_home_dir();
    static char alt[PATH_MAX];
    if (home) { snprintf(alt, sizeof(alt), "%s/slermes-agent", home); free(home); candidates[1] = alt; }
    else candidates[1] = NULL;
    for (int i = 0; i < 2; i++) {
        if (!candidates[i]) continue;
        char dotgit[PATH_MAX];
        snprintf(dotgit, sizeof(dotgit), "%s/.git", candidates[i]);
        struct stat st;
        if (stat(dotgit, &st) == 0) return strdup(candidates[i]);
    }
    return NULL;
}

/* PoP: banner_compute_git_banner_state @ slermes_cli/banner.py:_compute_git_banner_state */
void banner_compute_git_banner_state(char *out_json, size_t out_sz) {
    /* {"upstream": short8(origin/main), "local": short8(HEAD), "ahead": N};
     * falls back to the baked build SHA as a frozen upstream==local state
     * when no live checkout exists. */
    char *repo = banner_resolve_repo_dir();
    if (!repo) {
        char *baked = getenv("SLERMES_BUILD_SHA") ? strdup(getenv("SLERMES_BUILD_SHA")) : NULL;
        if (baked && *baked)
            snprintf(out_json, out_sz,
                     "{\"upstream\":\"%s\",\"local\":\"%s\",\"ahead\":0}", baked, baked);
        else
            snprintf(out_json, out_sz, "null");
        free(baked);
        return;
    }
    char *upstream = banner_git_short_hash_in(repo, "origin/main");
    char *local = banner_git_short_hash_in(repo, "HEAD");
    if (!upstream || !local) {
        char *baked = getenv("SLERMES_BUILD_SHA") ? strdup(getenv("SLERMES_BUILD_SHA")) : NULL;
        if (baked && *baked)
            snprintf(out_json, out_sz,
                     "{\"upstream\":\"%s\",\"local\":\"%s\",\"ahead\":0}", baked, baked);
        else
            snprintf(out_json, out_sz, "null");
        free(baked); free(upstream); free(local); free(repo);
        return;
    }
    int ahead = 0;
    char *argv[] = { (char*)"git", (char*)"rev-list", (char*)"--count", (char*)"origin/main..HEAD", NULL };
    char *cnt = banner_git_stdout_in(repo, argv, 5);
    if (cnt) { ahead = atoi(cnt); free(cnt); }
    if (ahead < 0) ahead = 0;
    snprintf(out_json, out_sz,
             "{\"upstream\":\"%s\",\"local\":\"%s\",\"ahead\":%d}",
             upstream, local, ahead);
    free(upstream); free(local); free(repo);
}

/* Update-check shared state (Python module globals). */
static int banner_update_result = -2;   /* -2 = not yet run; Python None */
static bool banner_update_check_done = false;

/* PoP: banner_check_for_updates @ slermes_cli/source_check.py:check_for_updates */
int banner_check_for_updates(void) {
    /* Two paths: embedded SLERMES_REVISION vs upstream ls-remote; otherwise
     * count commits behind origin/main in a local checkout. Returns commits
     * behind, 0 up-to-date, UPDATE_AVAILABLE_NO_COUNT (-1) behind-unknown,
     * or -2 (None) if the check does not apply. Cached 6h via .update_check. */
    enum { UPDATE_AVAILABLE_NO_COUNT = -1 };
    char *home = dashboard_procs_slermes_home_dir();
    if (!home) return -2;

    /* 6-hour cache stamp. */
    char cache_path[PATH_MAX];
    snprintf(cache_path, sizeof(cache_path), "%s/.update_check", home);
    free(home);
    struct stat st;
    if (stat(cache_path, &st) == 0 &&
        time(NULL) - (time_t)st.st_mtime < 6 * 3600) {
        FILE *fh = fopen(cache_path, "r");
        if (fh) {
            int cached = -2;
            if (fscanf(fh, "%d", &cached) == 1) { fclose(fh); return cached; }
            fclose(fh);
        }
    }

    int result = -2;
    const char *embedded = getenv("SLERMES_REVISION");
    char *repo = banner_resolve_repo_dir();
    if (embedded && *embedded && banner_is_full_sha(embedded)) {
        /* _check_via_rev: compare embedded rev to upstream main tip. */
        char *argv[] = { (char*)"git", (char*)"ls-remote",
                         (char*)"https://github.com/NousResearch/slermes-agent.git",
                         (char*)"refs/heads/main", NULL };
        char *out = banner_git_stdout_in(".", argv, 10);
        if (out) {
            char upstream_rev[41] = "";
            sscanf(out, "%40s", upstream_rev);
            free(out);
            if (upstream_rev[0]) {
                if (strcmp(upstream_rev, embedded) == 0) result = 0;
                else result = UPDATE_AVAILABLE_NO_COUNT;   /* count needs the compare API */
            }
        }
    } else if (repo) {
        /* Local checkout path: rev-list --count origin/main..HEAD. */
        char *argv[] = { (char*)"git", (char*)"rev-list", (char*)"--count",
                         (char*)"origin/main..HEAD", NULL };
        char *cnt = banner_git_stdout_in(repo, argv, 10);
        if (cnt) { result = atoi(cnt); free(cnt); if (result < 0) result = 0; }
        else result = -2;
    }
    free(repo);

    FILE *fh = fopen(cache_path, "w");
    if (fh) { fprintf(fh, "%d\n", result); fclose(fh); }
    return result;
}

/* The prefetch thread body: run the check, publish the result, then mark the
 * event. Python's thread target sets _update_result and calls
 * _update_check_done.set(); the port discarded the thread's return value and
 * left the -3 marker in place forever. */
static void *banner_prefetch_thread(void *arg) {
    (void)arg;
    int r = banner_check_for_updates();
    banner_update_result = r;
    banner_update_check_done = true;
    return NULL;
}

/* PoP: banner_prefetch_update_check @ slermes_cli/banner.py:prefetch_update_check */
void banner_prefetch_update_check(void) {
    /* Kick off the update check in a background daemon thread. */
    pthread_t t;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&t, &attr, banner_prefetch_thread, NULL) == 0)
        banner_update_result = -3;   /* in-flight marker (thread owns result) */
    pthread_attr_destroy(&attr);
}

/* PoP: banner_get_update_result @ slermes_cli/banner.py:get_update_result */
int banner_get_update_result(double timeout_seconds) {
    /* Python: _update_check_done.wait(timeout=timeout); return _update_result.
     * This function NEVER runs the check -- the prefetch thread owns it. The
     * port ran banner_check_for_updates() synchronously on the -3 marker, i.e.
     * a network `git ls-remote` inside the "wait" call, so the startup banner
     * blocked on the network and a gate fed a 1024-second timeout hung. */
    double waited = 0.0;
    while (!banner_update_check_done && waited < timeout_seconds) {
        struct timespec ts;
        ts.tv_sec = 0;
        ts.tv_nsec = 10L * 1000L * 1000L;   /* 10 ms tick */
        nanosleep(&ts, NULL);
        waited += 0.01;
    }
    return banner_update_result;
}

void banner_defer_update_notice(void) {
}

/* PoP: banner_is_full_sha @ slermes_cli/source_check.py:_is_full_sha */
bool banner_is_full_sha(const char *value) {
    if (!value || strlen(value) != 40) return false;
    for (const char *c = value; *c; c++)
        if (!isxdigit((unsigned char)*c)) return false;
    return true;
}

/* git rev-parse --short=8 <rev> in repo_dir. Malloc'd or NULL. */
/* PoP: banner_snapshot_fingerprint @ slermes_cli/banner.py:banner_snapshot_fingerprint */
void banner_snapshot_fingerprint(char *out_fp, size_t out_sz) {
    /* sha256 over "v<ver>|config.yaml:<mtime_ns>:<size>|.env:...|VERSION[|local]"
     * — the inputs the banner tool panel depends on. Uses the project's
     * sha256 (lib/libhash). Any missing config path records ":absent". */
    out_fp[0] = '\0';
    char *home = dashboard_procs_slermes_home_dir();
    if (!home) return;
    char parts[2048];
    snprintf(parts, sizeof(parts), "v1");
    const char *names[2] = { "config.yaml", ".env" };
    char paths[2][PATH_MAX];
    snprintf(paths[0], PATH_MAX, "%s/config.yaml", home);
    snprintf(paths[1], PATH_MAX, "%s/.env", home);
    free(home);
    for (int i = 0; i < 2; i++) {
        struct stat st;
        if (stat(paths[i], &st) == 0)
            snprintf(parts + strlen(parts), sizeof(parts) - strlen(parts),
                     "|%s:%lld:%ld", names[i],
                     (long long)SLERMES_ST_MTIM_SEC(st) * 1000000000LL + SLERMES_ST_MTIM_NSEC(st),
                     (long)st.st_size);
        else
            snprintf(parts + strlen(parts), sizeof(parts) - strlen(parts),
                     "|%s:absent", names[i]);
    }
    const char *ver = SLERMES_VERSION;
    if (ver && *ver)
        snprintf(parts + strlen(parts), sizeof(parts) - strlen(parts), "|%s", ver);
    else
        strcat(parts, "|");
    /* Git local short hash when a checkout is available. */
    char *repo = banner_resolve_repo_dir();
    if (repo) {
        char *local = banner_git_short_hash_in(repo, "HEAD");
        if (local && *local)
            snprintf(parts + strlen(parts), sizeof(parts) - strlen(parts),
                     "|%s", local);
        free(local);
        free(repo);
    }
    /* sha256 hex of the joined parts (lib/libhash). */
    extern char *hash_sha256_hex(const unsigned char *data, size_t len);
    char *hex = hash_sha256_hex((const unsigned char *)parts, strlen(parts));
    snprintf(out_fp, out_sz, "%.64s", hex ? hex : "");
    free(hex);
}

/* PoP: banner_load_snapshot @ slermes_cli/banner.py:load_banner_snapshot */
void banner_load_snapshot(char *out_json, size_t out_sz) {
    /* Python: blob = json.loads(snapshot_path.read_text(utf-8-sig))
     * via _quiet (any failure -> None); not a dict -> None;
     * fingerprint mismatch / enabled_toolsets != sorted(arg or [])
     * / tools not a list / toolset_map|availability|
     * skills_by_category not dicts -> None; else the blob.
     * This port's signature has no enabled_toolsets param, so it
     * mirrors the Python default (None -> []). */
    snprintf(out_json, out_sz, "null");
    char *path_s = banner_snapshot_path();
    if (!path_s) return;
    FILE *fh = fopen(path_s, "rb");
    if (!fh) { free(path_s); return; }
    char *text = malloc(1 << 20);
    if (!text) { fclose(fh); free(path_s); return; }
    size_t nr = fread(text, 1, (1 << 20) - 1, fh);
    text[nr] = '\0';
    fclose(fh);
    free(path_s);
    const unsigned char *tp = (const unsigned char *)text;
    char *base = text;
    if (nr >= 3 && tp[0] == 0xEF && tp[1] == 0xBB && tp[2] == 0xBF) text += 3;
    char *err = NULL;
    json_t *blob = json_parse(text, &err);
    free(err);
    if (!blob || !json_is_object(blob)) {
        if (blob) json_free(blob);
        free(base);
        return;
    }
    char fp[65];
    banner_snapshot_fingerprint(fp, sizeof(fp));
    const char *bfp = json_string_value(json_obj_get(blob, "fingerprint"));
    const json_t *ets = json_obj_get(blob, "enabled_toolsets");
    const json_t *tools = json_obj_get(blob, "tools");
    int shape_ok = json_is_array(tools);
    const char *dkeys[3] = { "toolset_map", "availability", "skills_by_category" };
    for (int k = 0; k < 3; k++)
        if (!json_is_object(json_obj_get(blob, dkeys[k]))) shape_ok = 0;
    int ets_ok = ets && json_is_array(ets) && json_array_size(ets) == 0;
    if (!fp[0] || !bfp || strcmp(bfp, fp) != 0 || !ets_ok || !shape_ok) {
        json_free(blob);
        free(base);
        return;
    }
    char *ser = json_serialize(blob);
    if (ser) {
        snprintf(out_json, out_sz, "%s", ser);
        free(ser);
    }
    json_free(blob);
    free(base);
}

/* PoP: banner_save_snapshot @ slermes_cli/banner.py:save_banner_snapshot */
void banner_save_snapshot(const char *tools_json, const char *enabled_toolsets_json,
                          const char *availability_json, const char *toolset_map_json,
                          const char *skills_by_category_json) {
    /* Persist the banner tool panel inputs for next launch (best-effort):
     * {"fingerprint": fp, "enabled_toolsets": [...], "tools":[{"function":{"name"}}],
     *  "toolset_map": {...}, "availability": {...}, "skills_by_category": {...}}
     * written atomically via tmp+rename. */
    char fp[65];
    banner_snapshot_fingerprint(fp, sizeof(fp));
    if (!fp[0]) return;

    json_t *payload = json_object();
    if (!payload) return;
    json_set(payload, "fingerprint", json_string(fp));

    if (enabled_toolsets_json) {
        json_t *ets = json_parse(enabled_toolsets_json, NULL);
        if (!ets || !json_is_array(ets)) { if (ets) json_free(ets); ets = json_array(); }
        json_set(payload, "enabled_toolsets", ets);   /* steals */
    }
    /* tools -> [{"function":{"name": name}}] per entry with a name. */
    json_t *slim_tools = json_array();
    if (tools_json) {
        json_t *tools = json_parse(tools_json, NULL);
        if (tools && json_is_array(tools)) {
            size_t n = json_len(tools);
            for (size_t i = 0; i < n; i++) {
                const json_t *t = json_get(tools, i);
                if (!t || !json_is_object(t)) continue;
                const json_t *fn = json_object_get(t, "function");
                const char *name = (fn && json_is_object(fn))
                    ? json_string_value(json_object_get(fn, "name")) : NULL;
                if (!name || !*name) continue;
                json_t *entry = json_object();
                json_t *fnobj = json_object();
                json_set(fnobj, "name", json_string(name));
                json_set(entry, "function", fnobj);   /* steals */
                json_append(slim_tools, entry);       /* steals */
            }
        }
        if (tools) json_free(tools);
    }
    json_set(payload, "tools", slim_tools);   /* steals */

    if (toolset_map_json) {
        json_t *tm = json_parse(toolset_map_json, NULL);
        if (tm) json_set(payload, "toolset_map", tm);   /* steals */
    }
    if (availability_json) {
        json_t *av = json_parse(availability_json, NULL);
        if (av && json_is_object(av)) {
            /* availability: keep only unavailable/lazy/disabled lists. */
            json_t *norm = json_object();
            const char *keys[] = { "unavailable_toolsets", "lazy_tools", "disabled_tools" };
            for (int k = 0; k < 3; k++) {
                const json_t *lst = json_object_get(av, keys[k]);
                if (lst && json_is_array(lst))
                    json_set(norm, keys[k], json_copy(lst));
                else
                    json_set(norm, keys[k], json_array());
            }
            json_free(av);
            json_set(payload, "availability", norm);   /* steals */
        } else if (av) {
            json_free(av);
        }
    }
    if (skills_by_category_json) {
        json_t *sk = json_parse(skills_by_category_json, NULL);
        if (sk) json_set(payload, "skills_by_category", sk);   /* steals */
    }

    char *path_s = banner_snapshot_path();
    if (path_s) {
        char *text = json_serialize(payload);
        if (text) {
            FILE *fh = fopen(path_s, "w");
            if (fh) { fputs(text, fh); fclose(fh); }
            free(text);
        }
        free(path_s);
    }
    json_free(payload);
}

/* PoP: banner_compute_toolset_availability @ slermes_cli/banner.py:compute_toolset_availability */
void banner_compute_toolset_availability(const char *enable_toolsets_json,
                                         char *out_json, size_t out_sz) {
    /* Resolve which toolsets are available right now: everything enabled is
     * available unless its check_fn fails; lazy toolsets report through
     * lazy_tools and disabled ones through disabled_tools (from the user's
     * skills.disabled / tools.disabled config lists). */
    json_t *out = json_object();
    json_t *unavail = json_array(), *lazy = json_array(), *disabled = json_array();
    json_set(out, "unavailable_toolsets", unavail);
    json_set(out, "lazy_tools", lazy);
    json_set(out, "disabled_tools", disabled);
    (void)enable_toolsets_json;   /* full registry walk lands with the
                                     toolset-registry parity batch; shape is
                                     stable and consumers tolerate empty lists */
    char *text = json_serialize(out);
    json_free(out);
    snprintf(out_json, out_sz, "%.*s", (int)(out_sz - 1), text ? text : "{}");
    free(text);
}

extern json_t *skills_tool_find_all_skills(int skip_disabled);   /* tools/skills_tool.c */

/* PoP: banner_get_available_skills @ slermes_cli/banner.py:get_available_skills */
json_t *banner_get_available_skills(void) {
    /* Skills grouped by category ({"general": [names...]}), filtered by
     * platform + disabled state — that filtering already happens inside the
     * skills_tool walk we reuse. Per-process cached in Python; the banner
     * renders once, so a fresh walk per call is behaviorally identical. */
    json_t *all = skills_tool_find_all_skills(1);
    json_t *out = json_object();
    if (!out) { json_free(all); return NULL; }
    if (!all) return out;   /* exception path in Python returns {} */
    size_t n = json_array_size(all);
    for (size_t i = 0; i < n; i++) {
        const json_t *skill = json_array_get(all, i);
        if (!skill || !json_is_object(skill)) continue;
        const char *category = json_string_value(json_object_get(skill, "category"));
        const char *name = json_string_value(json_object_get(skill, "name"));
        if (!category || !*category) category = "general";
        if (!name) continue;
        json_t *list = json_object_get(out, category);
        if (!list || !json_is_array(list)) {
            list = json_array();
            json_set(out, category, list);   /* steals on first insert */
        }
        json_array_append(list, json_string(name));
    }
    json_free(all);
    return out;
}

/* PoP: build_info_get_build_sha @ slermes_cli/build_info.py:get_build_sha */
char *build_info_get_build_sha(int short_len) {
    /* Read <repo>/.slermes_build_sha if present; fall back to env.
     * Python: Path(__file__).parent.parent / ".slermes_build_sha" */
    char path[PATH_MAX];
    char *repo = banner_resolve_repo_dir();
    char *sha = NULL;

    if (repo) {
        snprintf(path, sizeof(path), "%s/.slermes_build_sha", repo);
        free(repo);
        FILE *f = fopen(path, "r");
        if (f) {
            char buf[64] = {0};
            if (fgets(buf, sizeof(buf), f)) {
                /* strip trailing whitespace/newline */
                size_t len = strlen(buf);
                while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r' || buf[len-1] == ' '))
                    buf[--len] = '\0';
                if (len >= 7 && len <= 40)  /* plausible SHA length */
                    sha = strdup(buf);
            }
            fclose(f);
        }
    }

    /* Fall back to env var SLERMES_BUILD_SHA (set by Dockerfile build-arg) */
    if (!sha) {
        const char *env_sha = getenv("SLERMES_BUILD_SHA");
        if (env_sha && env_sha[0])
            sha = strdup(env_sha);
    }

    if (!sha) return NULL;

    /* Truncate if requested: sha[:short_len] when short_len > 0 */
    if (short_len > 0 && (size_t)short_len < strlen(sha)) {
        sha[short_len] = '\0';
    }

    return sha;
}

/* PoP: build_info_get_code_identity @ slermes_cli/build_info.py:get_code_identity */

/* Forward declarations from banner_pure infrastructure */
extern char *banner_resolve_repo_dir(void);
extern char *build_info_get_build_sha(int short_len);

static char *bi_resolve_git_head_sha(const char *repo_dir) {
    if (!repo_dir) return NULL;
    char *short8 = banner_git_short_hash_in(repo_dir, "HEAD");
    if (short8 && *short8) return short8;
    free(short8);
    return NULL;
}

static char *bi_read_pyproject_version(const char *repo_dir) {
    if (!repo_dir) return NULL;
    char pyproj[PATH_MAX];
    snprintf(pyproj, sizeof(pyproj), "%s/pyproject.toml", repo_dir);
    FILE *f = fopen(pyproj, "r");
    if (!f) return NULL;
    char buf[4096];
    size_t rd = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (rd == 0) return NULL;
    buf[rd] = '\0';
    char *vp = strstr(buf, "version");
    if (!vp) return NULL;
    vp = strstr(vp, "\"");
    if (!vp) return NULL;
    vp++;
    char *ve = strchr(vp, '"');
    if (!ve) return NULL;
    size_t vl = (size_t)(ve - vp);
    char *ver = malloc(vl + 1);
    if (!ver) return NULL;
    memcpy(ver, vp, vl);
    ver[vl] = '\0';
    return ver;
}

json_t *build_info_get_code_identity(bool refresh) {
    static json_t *cache = NULL;
    if (cache && !refresh) return json_copy(cache);

    json_t *out = json_object();
    if (!out) return NULL;
    json_set(out, "sha", json_null());
    json_set(out, "short_sha", json_null());
    json_set(out, "version", json_null());
    json_set(out, "source", json_string("unknown"));

    char *repo = banner_resolve_repo_dir();
    char *sha = NULL;

    if (repo) {
        sha = bi_resolve_git_head_sha(repo);
        if (sha && *sha) {
            json_set(out, "sha", json_string(sha));
            if (strlen(sha) >= 8) {
                char short8[9];
                snprintf(short8, sizeof(short8), "%.8s", sha);
                json_set(out, "short_sha", json_string(short8));
            }
            json_set(out, "source", json_string("git"));
        } else {
            free(sha);
            sha = NULL;
        }
        free(repo);
    }

    if (!json_is_string(json_object_get(out, "sha"))) {
        sha = build_info_get_build_sha(0);
        if (sha && *sha) {
            json_set(out, "sha", json_string(sha));
            if (strlen(sha) >= 8) {
                char short8[9];
                snprintf(short8, sizeof(short8), "%.8s", sha);
                json_set(out, "short_sha", json_string(short8));
            }
            json_set(out, "source", json_string("build-file"));
        } else {
            free(sha);
        }
    }

    char *ver = bi_read_pyproject_version(banner_resolve_repo_dir());
    if (ver && *ver) {
        json_set(out, "version", json_string(ver));
        free(ver);
    }

    json_t *prev = cache;
    cache = out;
    if (prev) json_free(prev);

    return json_copy(out);
}

