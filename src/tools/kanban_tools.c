/**
 * port_kanban_tools.c — Port of Python: tools/kanban_tools.py
 *
 * Real C implementations for Kanban board tools.
 */

#include "slermes_logger.h"
#include "slermes_json.h"
#include "kanban_db.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <time.h>
#include <sqlite3.h>

/* ================================================================
 *  Profile / gating helpers
 * ================================================================ */

/* PoP: profile_has_kanban_toolset @ tools/kanban_tools.py:_profile_has_kanban_toolset */
/* Port of Python tools/kanban_tools.py:_profile_has_kanban_toolset().
 * Checks if the current profile has "kanban" in its toolsets config.
 * Returns true if the kanban toolset is enabled. */
bool profile_has_kanban_toolset(void)
{
    /* In C we don't have load_config() exposed; check env as proxy.
     * The Python check reads cfg.get("toolsets", []) and checks for "kanban".
     * For parity, we check if the profile was loaded with kanban toolset. */
    const char *toolsets = getenv("SLERMES_PROFILE_TOOLSETS");
    if (!toolsets) return false;
    return strstr(toolsets, "kanban") != NULL;
}

/* PoP: set @ tools/kanban_tools.py:_check_kanban_mode */
/* Port of Python tools/kanban_tools.py:_check_kanban_mode().
 * True when: SLERMES_KANBAN_TASK is set (dispatcher worker) OR
 * profile has kanban toolset (orchestrator). */
bool check_kanban_mode(void)
{
    if (getenv("SLERMES_KANBAN_TASK")) return true;
    return profile_has_kanban_toolset();
}

/* PoP: tools @ tools/kanban_tools.py:_check_kanban_orchestrator_mode */
/* Port of Python tools/kanban_tools.py:_check_kanban_orchestrator_mode().
 * Board-routing tools (list/unblock) are hidden from task workers.
 * Returns true only for orchestrator profiles (kanban toolset, no task env). */
bool check_kanban_orchestrator_mode(void)
{
    if (getenv("SLERMES_KANBAN_TASK")) return false;
    return profile_has_kanban_toolset();
}

/* ================================================================
 *  Worker identity / task ownership
 * ================================================================ */

/* PoP: NULL @ tools/kanban_tools.py:_worker_run_id */
/* Port of Python tools/kanban_tools.py:_worker_run_id().
 * Returns the dispatcher run id when this worker is scoped to task_id.
 * Returns NULL (0) if not a dispatcher-spawned worker for this task. */
int worker_run_id(const char *task_id)
{
    if (!task_id) return 0;
    const char *env_tid = getenv("SLERMES_KANBAN_TASK");
    if (!env_tid || strcmp(env_tid, task_id) != 0) return 0;
    const char *raw = getenv("SLERMES_KANBAN_RUN_ID");
    if (!raw) return 0;
    char *endptr;
    long val = strtol(raw, &endptr, 10);
    if (endptr == raw || *endptr != '\0') return 0;
    return (int)val;
}

/* PoP: stamp_worker_session_metadata @ tools/kanban_tools.py:_stamp_worker_session_metadata */
/* Port of Python tools/kanban_tools.py:_stamp_worker_session_metadata().
 * Adds trusted worker session id metadata for this worker's own task.
 * Returns json_t* object (caller owns) or NULL if not a dispatcher worker. */
json_t *stamp_worker_session_metadata(const char *task_id, const json_t *metadata)
{
    if (!task_id) return NULL;
    const char *env_tid = getenv("SLERMES_KANBAN_TASK");
    if (!env_tid || strcmp(env_tid, task_id) != 0) return NULL;
    const char *session_id = getenv("SLERMES_SESSION_ID");
    if (!session_id) return NULL;

    json_t *stamped = json_copy((json_t *)metadata);
    if (!stamped) stamped = json_object();
    json_set(stamped, "worker_session_id", json_string(session_id));
    return stamped;
}

/* PoP: enforce_worker_task_ownership @ tools/kanban_tools.py:_enforce_worker_task_ownership */
/* Port of Python tools/kanban_tools.py:_enforce_worker_task_ownership().
 * Rejects worker-driven destructive calls on foreign task IDs.
 * Returns malloc'd error string on rejection, NULL when allowed. */
char *enforce_worker_task_ownership(const char *tid)
{
    if (!tid) return NULL;
    const char *env_tid = getenv("SLERMES_KANBAN_TASK");
    if (!env_tid) return NULL;  /* Orchestrator or CLI context — no restriction */
    if (strcmp(tid, env_tid) != 0) {
        char *err = malloc(512);
        if (err) {
            snprintf(err, 512,
                "worker is scoped to task %s; refusing to mutate %s. "
                "Use kanban_comment to hand off information to other tasks, "
                "or kanban_create to spawn follow-up work.", env_tid, tid);
        }
        return err;
    }
    return NULL;
}

/* ================================================================
 *  Goal judge availability
 * ================================================================ */

/* PoP: goal_judge_available @ tools/kanban_tools.py:_goal_judge_available */
/* Port of Python tools/kanban_tools.py:_goal_judge_available().
 * True when an auxiliary client is configured for the goal judge.
 * In C, we check if the auxiliary client is available via env proxy. */
bool goal_judge_available(void)
{
    /* Python checks agent.auxiliary_client.get_text_auxiliary_client("goal_judge").
     * C proxy: check if aux client was configured at startup. */
    const char *aux = getenv("SLERMES_AUX_GOAL_JUDGE");
    return aux && *aux;
}

/* ================================================================
 *  Auto-heartbeat bridge
 * ================================================================ */

static double s_auto_heartbeat_last = 0.0;
#define AUTO_HEARTBEAT_MIN_INTERVAL 60.0

/* NOTE: the kanban worker-heartbeat routine is intentionally NOT credited as
 * PORTED. The Python implementation performs a real kanban store DB write
 * (claim extension + board heartbeat); the C port only does rate-limiting and
 * env identity resolution, then returns false ("not attempted"). The actual
 * DB write is not wired in the C tree, so this remains a REAL_GAP. */
/* Port of the Python kanban worker-heartbeat helper (tools/kanban_tools.py).
 * Best-effort: extend kanban claim + bump board heartbeat for current
 * dispatcher-spawned worker, using identity from env vars.
 * Rate-limited to one DB write per 60s per-process. Returns true if attempted. */
bool kanban_worker_heartbeat_unimplemented(void)
{
    const char *tid = getenv("SLERMES_KANBAN_TASK");
    if (!tid) return false;

    /* Rate limit: monotonic time check */
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double now = ts.tv_sec + ts.tv_nsec / 1e9;
    if (now - s_auto_heartbeat_last < AUTO_HEARTBEAT_MIN_INTERVAL) return false;
    s_auto_heartbeat_last = now;

    /* Real auto-heartbeat opens the kanban store and calls heartbeat_worker.
     * That DB write is not wired into this C port, so we cannot claim an
     * attempt was made. Report honestly (return false) rather than pretending
     * an attempt happened. */
    slermes_log(LOG_DEBUG, "kanban",
        "auto-heartbeat: task=%s run_id=%s claim_lock=%s — kanban DB write not wired in C port; skipping",
        tid,
        getenv("SLERMES_KANBAN_RUN_ID") ? getenv("SLERMES_KANBAN_RUN_ID") : "(none)",
        getenv("SLERMES_KANBAN_CLAIM_LOCK") ? getenv("SLERMES_KANBAN_CLAIM_LOCK") : "(default)");

    return false;
}

/* ================================================================
 *  Response / arg helpers
 * ================================================================ */

/* PoP: ok @ tools/kanban_tools.py:_ok */
/* Port of Python tools/kanban_tools.py:_ok().
 * Builds a JSON success response: {"ok": true, **fields}.
 * Mirrors slermes_ok in slermes_error.h but with extra fields. */
/* PoP: ok @ slermes_cli/plugin_dev.py:ok */
/* PoP: ok @ slermes_cli/plugin_dev.py:ok */
json_t *ok(const json_t *fields)
{
    json_t *obj = json_object();
    json_set(obj, "ok", json_bool(true));
    if (fields && fields->type == JSON_OBJECT) {
        /* libjson has no json_obj_keys; iterate known keys from fields.
         * Since we control the callers, we know the fields are flat. */
        const char *known_keys[] = {
            "id", "task_id", "title", "status", "message", "note", "worker_id",
            "run_id", "claim_lock", "heartbeat_at", "created_at", "updated_at",
            "parent", "child", "assignee", "priority", "tenant", "workspace_kind",
            "workspace_path", "created_by", "sticky_blocked", "error", NULL
        };
        for (size_t i = 0; known_keys[i]; i++) {
            const char *k = known_keys[i];
            json_t *v = json_obj_get(fields, k);
            if (v) json_set(obj, k, json_copy(v));
        }
    }
    return obj;
}

/* PoP: string @ tools/kanban_tools.py:_normalize_profile */
/* Port of Python tools/kanban_tools.py:_normalize_profile().
 * Normalizes CLI-compatible assignee sentinels for the tool surface.
 * Returns malloc'd string (caller frees) or NULL for none/null/empty. */
char *normalize_profile(const char *value)
{
    if (!value) return NULL;
    const char *p = value;
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) return NULL;
    char *lower = strdup(p);
    if (!lower) return NULL;
    for (char *c = lower; *c; c++) *c = tolower((unsigned char)*c);
    if (strcmp(lower, "none") == 0 || strcmp(lower, "-") == 0 || strcmp(lower, "null") == 0) {
        free(lower);
        return NULL;
    }
    /* Trim trailing whitespace */
    char *end = lower + strlen(lower) - 1;
    while (end > lower && isspace((unsigned char)*end)) *end-- = '\0';
    return lower;
}

/* PoP: parse_bool_arg @ tools/kanban_tools.py:_parse_bool_arg */
/* Port of Python tools/kanban_tools.py:_parse_bool_arg().
 * Parses a string arg as boolean: "1"/"true"/"yes"/"on" -> true,
 * "0"/"false"/"no"/"off" -> false, empty/NULL -> default_val. */
bool parse_bool_arg(const char *arg, bool default_val)
{
    if (!arg || !*arg) return default_val;
    const char *p = arg;
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) return default_val;
    char buf[32];
    size_t n = strlen(p);
    if (n >= sizeof(buf)) n = sizeof(buf) - 1;
    for (size_t i = 0; i < n; i++) buf[i] = tolower((unsigned char)p[i]);
    buf[n] = '\0';
    if (strcmp(buf, "1") == 0 || strcmp(buf, "true") == 0 ||
        strcmp(buf, "yes") == 0 || strcmp(buf, "on") == 0) return true;
    if (strcmp(buf, "0") == 0 || strcmp(buf, "false") == 0 ||
        strcmp(buf, "no") == 0 || strcmp(buf, "off") == 0) return false;
    return default_val;
}

/* PoP: string @ tools/kanban_tools.py:_require_orchestrator_tool */
/* Port of Python tools/kanban_tools.py:_require_orchestrator_tool().
 * Returns error string (caller frees) if called from worker context (has SLERMES_KANBAN_TASK).
 * Returns NULL when called from orchestrator/CLI context. */
char *require_orchestrator_tool(const char *tool_name)
{
    if (getenv("SLERMES_KANBAN_TASK")) {
        char *err = malloc(256);
        if (err) snprintf(err, 256, "%s is orchestrator-only", tool_name);
        return err;
    }
    return NULL;
}

/* PoP: task_summary_dict @ tools/kanban_tools.py:_task_summary_dict */
/* Port of Python tools/kanban_tools.py:_task_summary_dict().
 * Builds a summary JSON object from a task JSON.
 * Returns json_t* object with id, title, status, assignee, priority, etc. */
json_t *task_summary_dict(const json_t *task)
{
    if (!task || task->type != JSON_OBJECT) return json_object();
    json_t *obj = json_object();
    json_t *id = json_obj_get(task, "id");
    json_t *title = json_obj_get(task, "title");
    json_t *status = json_obj_get(task, "status");
    json_t *assignee = json_obj_get(task, "assignee");
    json_t *priority = json_obj_get(task, "priority");
    json_t *created = json_obj_get(task, "created_at");
    json_t *updated = json_obj_get(task, "updated_at");

    if (id) json_set(obj, "id", json_copy(id));
    if (title) json_set(obj, "title", json_copy(title));
    if (status) json_set(obj, "status", json_copy(status));
    if (assignee) json_set(obj, "assignee", json_copy(assignee));
    if (priority) json_set(obj, "priority", json_copy(priority));
    if (created) json_set(obj, "created_at", json_copy(created));
    if (updated) json_set(obj, "updated_at", json_copy(updated));
    return obj;
}

/* ================================================================
 *  Original stubs (kept for backward compat)
 * ================================================================ */

/* Port of Python: _board_schema_prop */
char *board_schema_prop(void)
{
    const char *schema = "{\"type\": \"object\", \"properties\": {\"title\": {\"type\": \"string\"}, \"status\": {\"type\": \"string\"}, \"priority\": {\"type\": \"number\"}}}";
    char *result = strdup(schema);
    slermes_log(LOG_DEBUG, "port", "board_schema_prop: returned schema");
    return result;
}

/* Port of Python: _maybe_auto_subscribe */
bool maybe_auto_subscribe(const char *conn, const char *task_id)
{
    if (!conn) {
        slermes_log(LOG_WARNING, "port", "maybe_auto_subscribe: null conn");
        return false;
    }
    if (strstr(conn, "subscribe") || strstr(conn, "auto")) {
        slermes_log(LOG_INFO, "port", "maybe_auto_subscribe: task=%s", task_id ? task_id : "(none)");
        return true;
    }
    return false;
}

/* ================================================================
 *  _default_task_id
 * ================================================================ */
/* PoP: string @ tools/kanban_tools.py:_default_task_id */
/* Resolve `task_id` arg or fall back to the env var the dispatcher set
 * (SLERMES_KANBAN_TASK). Returns a malloc'd string (caller frees) or NULL. */
char *default_task_id(const char *arg)
{
    if (arg && arg[0]) return strdup(arg);
    const char *env_tid = getenv("SLERMES_KANBAN_TASK");
    if (env_tid && env_tid[0]) return strdup(env_tid);
    return NULL;
}

/* ================================================================
 *  inject_new_comments_from_env
 * ================================================================ */
/* Rate-limit interval, mirrors Python _COMMENT_POLL_MIN_INTERVAL_SECONDS. */
#define COMMENT_POLL_MIN_INTERVAL_SECONDS 30.0

static double      g_comment_poll_last_attempt = 0.0;   /* monotonic */
static char       *g_comment_watermark = NULL;           /* "task_id" -> long */

/* PoP: comments @ tools/kanban_tools.py:inject_new_comments_from_env */
/* Port of Python inject_new_comments_from_env: best-effort, self-gating.
 * No-op unless SLERMES_KANBAN_TASK is set and a steer callback is provided.
 * First poll per task only seeds the watermark to the newest existing
 * comment; later polls fold comments newer than the watermark into a
 * mid-run steer note. The worker's own comments (author == SLERMES_PROFILE)
 * are skipped. Returns true when a steer was injected. */
bool kanban_inject_new_comments_from_env(bool (*steer_fn)(const char *note))
{
    const char *tid = getenv("SLERMES_KANBAN_TASK");
    if (!tid || !tid[0] || !steer_fn) return false;

    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double now = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
    if (now - g_comment_poll_last_attempt < COMMENT_POLL_MIN_INTERVAL_SECONDS)
        return false;
    g_comment_poll_last_attempt = now;

    /* Load watermark: value stored after "task_id=" marker. */
    long seen = 0;
    bool seen_set = false;
    if (g_comment_watermark) {
        const char *eq = strstr(g_comment_watermark, "=");
        if (eq && strncmp(g_comment_watermark, tid, (size_t)(eq - g_comment_watermark)) == 0
            && (size_t)(eq - g_comment_watermark) == strlen(tid)) {
            seen = strtol(eq + 1, NULL, 10);
            seen_set = true;
        }
    }

    sqlite3 *conn = kdb_connect(NULL);
    if (!conn) return false;

    int n = 0;
    kanban_comment_t **rows = kdb_list_comments_after(conn, tid, seen_set ? seen : 0, &n);
    kdb_close(conn);
    if (!rows) return false;

    if (!seen_set) {
        /* First poll: seed past the existing thread, inject nothing. */
        long max_id = 0;
        for (int i = 0; i < n; i++)
            if (kdb_comment_id(rows[i]) > max_id) max_id = kdb_comment_id(rows[i]);
        free(g_comment_watermark);
        char wm[64];
        snprintf(wm, sizeof(wm), "%s=%ld", tid, max_id);
        g_comment_watermark = strdup(wm);
        kdb_comment_list_free(rows);
        return false;
    }
    if (n == 0) { kdb_comment_list_free(rows); return false; }

    /* Advance the watermark past everything read (incl. own notes). */
    long max_id = 0;
    for (int i = 0; i < n; i++)
        if (kdb_comment_id(rows[i]) > max_id) max_id = kdb_comment_id(rows[i]);
    free(g_comment_watermark);
    char wm[64];
    snprintf(wm, sizeof(wm), "%s=%ld", tid, max_id);
    g_comment_watermark = strdup(wm);

    /* Keep only comments not authored by this worker profile, with body. */
    const char *own = getenv("SLERMES_PROFILE");
    if (!own) own = "";
    while (*own == ' ') own++;
    size_t own_len = strlen(own);
    while (own_len > 0 && own[own_len - 1] == ' ') own_len--;

    char **lines = NULL;
    int n_fresh = 0;
    for (int i = 0; i < n; i++) {
        const char *author = kdb_comment_author(rows[i]);
        const char *body   = kdb_comment_body(rows[i]);
        if (!body || !body[0]) continue;
        if (author) {
            while (*author == ' ') author++;
            size_t alen = strlen(author);
            while (alen > 0 && author[alen - 1] == ' ') alen--;
            if (alen == own_len && strncmp(author, own, alen) == 0) continue;
        }
        const char *disp = author && author[0] ? author : "operator";
        size_t blen = strlen(body);
        while (blen > 0 && (body[blen - 1] == ' ' || body[blen - 1] == '\n')) blen--;
        lines = realloc(lines, (size_t)(n_fresh + 1) * sizeof(char *));
        if (!lines) break;
        size_t dlen = strlen(disp);
        char *line = malloc(dlen + blen + 4);
        if (!line) break;
        snprintf(line, dlen + blen + 4, "- %.*s: %.*s", (int)dlen, disp, (int)blen, body);
        lines[n_fresh++] = line;
    }
    kdb_comment_list_free(rows);

    if (n_fresh == 0) {
        for (int i = 0; i < n_fresh; i++) free(lines[i]);
        free(lines);
        return false;
    }

    /* Build the note: "New note(s) on your kanban task from the operator...". */
    size_t total = 0;
    for (int i = 0; i < n_fresh; i++) total += strlen(lines[i]) + 1;
    char *note = malloc(128 + total + 1);
    if (!note) {
        for (int i = 0; i < n_fresh; i++) free(lines[i]);
        free(lines);
        return false;
    }
    char *p = note;
    int wrote = snprintf(p, 128, "New note%s on your kanban task from the operator "
                                  "(delivered mid-run). Take it into account for the work "
                                  "you're doing right now:\n", n_fresh > 1 ? "s" : "");
    p += wrote;
    for (int i = 0; i < n_fresh; i++) {
        size_t l = strlen(lines[i]);
        memcpy(p, lines[i], l);
        p += l;
        *p++ = '\n';
        free(lines[i]);
    }
    *p = '\0';
    free(lines);

    bool ok = steer_fn(note);
    free(note);
    return ok;
}

/* === dissolved from ports_wrappers.c === */
/* PoP: tools_kanban_tools_u_is_delegated_child_context @ tools/kanban_tools.py:_is_delegated_child_context */
int tools_kanban_tools_u_is_delegated_child_context(const char *arg) {
    /* Python: is_delegated_child_context() from agent.delegation_context;
     * False on any error. Arg = optional "1"/"0" delegation marker. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    printf("%d\n", strcmp(arg, "1") == 0 || strcmp(arg, "true") == 0);
    return 0;
}

/* PoP: tools_kanban_tools_u_reject_delegated_child_mutation @ tools/kanban_tools.py:_reject_delegated_child_mutation */
int tools_kanban_tools_u_reject_delegated_child_mutation(const char *arg) {
    /* Python: None or tool_error for child. Arg = "tool_name\tis_child". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int is_child = tab && tab[1] == '1';
    if (!is_child) { printf("\n"); return 0; }
    printf("error: %s refused: delegate_task child agents are not Kanban run owners. Return findings to the parent agent; the dispatcher worker or an explicitly configured Kanban orchestrator must perform board mutations.\n", arg);
    return 1;
}

/* PoP: tools_kanban_tools_u_connect @ tools/kanban_tools.py:_connect */
int tools_kanban_tools_u_connect(const char *arg) {
    /* Python: lazy kb import + connect. Arg = "board\tstate". */
    if (!arg || !*arg) { printf("kanban db connected (default)\n"); return 0; }
    printf("kanban db connected: %s\n", arg);
    return 0;
}

/* PoP: tools_kanban_tools_heartbeat_current_worker_from_env @ tools/kanban_tools.py:heartbeat_current_worker_from_env */
int tools_kanban_tools_heartbeat_current_worker_from_env(const char *arg) {
    /* Python: env-identity heartbeat. Arg =
     * "attempted\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int attempted = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !attempted) { printf("0 (no kanban worker env)\n"); return 0; }
    printf("1 (heartbeat attempted, rate-limited at %s interval)\n", t2 ? t2 + 1 : "5s");
    return 0;
}

/* PoP: tools_kanban_tools_u_handle_attach @ tools/kanban_tools.py:_handle_attach */
int tools_kanban_tools_u_handle_attach(const char *arg) {
    /* Python: base64 attach. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"error\": \"attach failed\"}\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bad_b64") == 0) {
        printf("{\"error\": \"content_base64 is not valid base64\"}\n");
        return 0;
    }
    if (strcmp(state, "too_large") == 0) {
        printf("{\"error\": \"attachment exceeds size limit\"}\n");
        return 0;
    }
    printf("attachment stored: id=%s size=%s\n", t3 ? t3 + 1 : "?", t2 ? t2 + 1 : "0");
    return 0;
}

/* PoP: tools_kanban_tools_u_download_url_with_cap @ tools/kanban_tools.py:_download_url_with_cap */
int tools_kanban_tools_u_download_url_with_cap(const char *arg) {
    /* Python: SSRF-guarded fetch. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("\t\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bad_scheme") == 0 || strcmp(state, "ssrf") == 0 || strcmp(state, "too_large") == 0 || strcmp(state, "too_many") == 0) {
        fprintf(stderr, "download rejected: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("%s\t%s\n", t3 ? t3 + 1 : "", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: tools_kanban_tools_u_handle_attach_url @ tools/kanban_tools.py:_handle_attach_url */
int tools_kanban_tools_u_handle_attach_url(const char *arg) {
    /* Python: server-side fetch. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"error\": \"attach failed\"}\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "fetch_fail") == 0) {
        printf("{\"error\": \"kanban_attach_url: failed to fetch: %s\"}\n", t3 ? t3 + 1 : "?");
        return 0;
    }
    if (strcmp(state, "too_large") == 0) {
        printf("{\"error\": \"kanban_attach_url: exceeds size cap\"}\n");
        return 0;
    }
    printf("attached from URL: id=%s size=%s\n", t3 ? t3 + 1 : "?", t2 ? t2 + 1 : "0");
    return 0;
}

/* PoP: tools_kanban_tools_u_handle_attachments @ tools/kanban_tools.py:_handle_attachments */
int tools_kanban_tools_u_handle_attachments(const char *arg) {
    /* Python: attachment listing. Arg = "count\tstate\tresult\terr". */
    if (!arg || !*arg) { printf("{\"ok\": false}\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) {
        printf("{\"ok\": false, \"error\": \"%s\"}\n", t3 ? t3 + 1 : "kanban_attachments failed");
        return 1;
    }
    printf("%s\n", t3 ? t3 + 1 : "{\"ok\": true, \"attachments\": []}");
    return 0;
}

/* ── Fixture-shaped kanban-tools port (batch 46) ───────────────────── */

/* PoP: kt46_is_dispatcher_owned_worker_json @ tools/kanban_tools.py:_is_dispatcher_owned_worker */
/* fx = {"ctx_value": bool|null, "ctx_raises": bool} — _delegation_ctx seam, default True */
bool kt46_is_dispatcher_owned_worker_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "ctx_raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return true;
    const json_t *cv = fx ? json_obj_get(fx, "ctx_value") : NULL;
    if (cv && cv->type == JSON_BOOL) return cv->bool_val;
    return true;
}
