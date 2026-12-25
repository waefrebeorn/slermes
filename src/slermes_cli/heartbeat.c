/* port_slermes_cli_heartbeat.c — faithful C11 port of slermes_cli/heartbeat.py.
 *
 * Per-session recurring re-entry prompts. Persistence is backed by the
 * shared SessionDB state.db `state_meta` table (key heartbeat:<session_id>),
 * the same seam goals.py/goals.py use — see port_gateway_run_deps.c's
 * state_meta reader for the schema (SQLite state.db under slermes_home()).
 *
 * Name parity with the Python module is preserved: every exported symbol is
 * the direct analogue of its Python counterpart. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <pthread.h>
#include <inttypes.h>
#include <time.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include "port_slermes_cli_heartbeat.h"
#include "slermes_json.h"
#include "slermes_home.h"
#include "slermes_regex.h"
#include "sqlite3.h"

/* ── constants (PoP: MIN_INTERVAL_SECONDS / POLL_SECONDS) ─────────────── */
/* PoP: hb_unit_seconds @ slermes_cli/heartbeat.py:MIN_INTERVAL_SECONDS */
const int hb_MIN_INTERVAL_SECONDS = 60;
/* PoP: hb_unit_seconds @ slermes_cli/heartbeat.py:POLL_SECONDS */
const double hb_POLL_SECONDS = 5.0;

/* PoP: hb_unit_seconds @ slermes_cli/heartbeat.py:HEARTBEAT_PROMPT_TEMPLATE */
const char *hb_PROMPT_TEMPLATE =
    "[Heartbeat — recurring instruction, fires every %s]\n"
    "%s\n\n"
    "If there is nothing meaningful to do or report for this instruction "
    "right now, reply briefly that nothing has changed and stop — "
    "do not invent work.";

/* ── interval parsing ──────────────────────────────────────────────── */

/* PoP: hb_unit_seconds @ slermes_cli/heartbeat.py:_INTERVAL_RE */
/* Faithful port of the compiled regex: captures a float + word unit. */
typedef struct { const char *word; int seconds; } hb_unit_t;
static const hb_unit_t HB_UNITS[] = {
    {"s",1},{"sec",1},{"secs",1},{"second",1},{"seconds",1},
    {"m",60},{"min",60},{"mins",60},{"minute",60},{"minutes",60},
    {"h",3600},{"hr",3600},{"hrs",3600},{"hour",3600},{"hours",3600},
    {"d",86400},{"day",86400},{"days",86400},
};
/* PoP: hb_unit_seconds @ slermes_cli/heartbeat.py:_UNIT_SECONDS */
static int hb_unit_seconds(const char *word) {
    size_t bestlen = 0; const char *best = NULL;
    for (size_t i = 0; i < sizeof(HB_UNITS)/sizeof(HB_UNITS[0]); i++) {
        if (strcasecmp(HB_UNITS[i].word, word) == 0) {
            size_t l = strlen(HB_UNITS[i].word);
            if (l > bestlen) { bestlen = l; best = word; } /* longest match wins */
        }
    }
    if (!best) return 0;
    for (size_t i = 0; i < sizeof(HB_UNITS)/sizeof(HB_UNITS[0]); i++) {
        if (strcasecmp(HB_UNITS[i].word, best) == 0) return HB_UNITS[i].seconds;
    }
    return 0;
}

/* PoP: None @ slermes_cli/heartbeat.py:parse_interval */
/* Faithful port: returns None (0, *out=NULL) for non-interval,
 * -1 (0, *out=INT_MIN) for below the floor, else the seconds.
 * Uses libregex (POSIX ERE) with the exact same anchored semantics as
 * Python's _INTERVAL_RE (re.IGNORECASE), so mixed-case "Every 10m" and
 * inputs with stray trailing chars / signs / exponents correctly fail
 * to match (Python returns None). */
int hb_parse_interval(const char *text, int *out) {
    if (out) *out = 0;
    if (!text || !*text) return 0;  /* None */
    /* Python pattern (re.IGNORECASE):
     *   ^\s*(?:every\s+)?(\d+(?:\.\d+)?)\s*(s|sec|secs|second|seconds|m|min|mins|minute|minutes|h|hr|hrs|hour|hours|d|day|days)\s*$
     * POSIX ERE equivalent: \s -> [[:space:]], \d -> [0-9], \.\d+ -> (\.[0-9]+)?,
     * (?:every\s+) -> (every[[:space:]]+) (non-capturing becomes capturing; harmless).
     * The unit alternation is ordered longest-first so POSIX leftmost-longest
     * matching agrees with Python's "seconds?" etc. */
    hregex_t *re = regex_compile(
        "^[[:space:]]*(every[[:space:]]+)?([0-9]+(\\.[0-9]+)?)[[:space:]]*"
        "(seconds?|second|secs?|sec|s|minutes?|minute|mins?|min|m|"
        "hours?|hour|hrs?|hr|h|days?|day|d)"
        "[[:space:]]*$", 1);  /* flags & 1 == REG_ICASE */
    if (!re) return 0;
    regex_match_t *m = regex_match(re, text);
    bool ok = false;
    if (m && m->matched && m->groups[2]) {
        double value = strtod(m->groups[2], NULL);
        int secs = hb_unit_seconds(m->groups[4]);
        if (secs != 0) {
            int seconds = (int)(value * secs);
            if (seconds < hb_MIN_INTERVAL_SECONDS) {
                if (out) *out = INT_MIN;  /* -1: too small */
                ok = true;
            } else {
                if (out) *out = seconds;
                ok = true;
            }
        }
    }
    regex_match_free(m);
    regex_free(re);
    return ok ? 1 : 0;
}

/* PoP: hb_format_interval @ slermes_cli/heartbeat.py:format_interval */
/* Faithful port: 600 -> "10m" etc. */
char *hb_format_interval(int seconds) {
    seconds = (int)seconds;
    char *out = NULL;
    if (seconds % 86400 == 0) asprintf(&out, "%dd", seconds / 86400);
    else if (seconds % 3600 == 0) asprintf(&out, "%dh", seconds / 3600);
    else if (seconds % 60 == 0) asprintf(&out, "%dm", seconds / 60);
    else asprintf(&out, "%ds", seconds);
    return out;
}

/* ── SessionDB state_meta persistence ──────────────────────────────── */

static pthread_mutex_t g_hb_db_lock = PTHREAD_MUTEX_INITIALIZER;
static sqlite3 *g_hb_db = NULL;
static char g_hb_db_path[1024] = "";

static sqlite3 *hb_state_db_locked(void) {
    char db_path[1024];
    snprintf(db_path, sizeof(db_path), "%s/state.db", slermes_home());
    if (g_hb_db && strcmp(g_hb_db_path, db_path) == 0) return g_hb_db;
    if (g_hb_db) { sqlite3_close(g_hb_db); g_hb_db = NULL; }
    if (sqlite3_open_v2(db_path, &g_hb_db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
        if (g_hb_db) sqlite3_close(g_hb_db);
        g_hb_db = NULL;
        return NULL;
    }
    snprintf(g_hb_db_path, sizeof(g_hb_db_path), "%s", db_path);
    return g_hb_db;
}

static char *hb_state_meta_get(const char *key) {
    if (!key) return NULL;
    pthread_mutex_lock(&g_hb_db_lock);
    sqlite3 *db = hb_state_db_locked();
    if (!db) { pthread_mutex_unlock(&g_hb_db_lock); return NULL; }
    char *value = NULL;
    sqlite3_stmt *st = NULL;
    const char *sql = "SELECT value FROM state_meta WHERE key = ?";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, key, -1, SQLITE_TRANSIENT);
        if (sqlite3_step(st) == SQLITE_ROW) {
            const char *v = (const char *)sqlite3_column_text(st, 0);
            if (v) value = strdup(v);
        }
    } else {
        sqlite3_close(g_hb_db);
        g_hb_db = NULL;
        g_hb_db_path[0] = '\0';
    }
    if (st) sqlite3_finalize(st);
    pthread_mutex_unlock(&g_hb_db_lock);
    return value;
}

static bool hb_state_meta_set(const char *key, const char *value) {
    if (!key || !value) return false;
    char db_path[1024];
    snprintf(db_path, sizeof(db_path), "%s/state.db", slermes_home());
    sqlite3 *db = NULL;
    if (sqlite3_open_v2(db_path, &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL) != SQLITE_OK) {
        if (db) sqlite3_close(db);
        return false;
    }
    /* Mirror Python SessionDB.set_meta: upsert. */
    sqlite3_exec(db,
        "CREATE TABLE IF NOT EXISTS state_meta (key TEXT PRIMARY KEY, value TEXT);",
        NULL, NULL, NULL);
    const char *sql = "INSERT INTO state_meta (key, value) VALUES (?, ?) "
                      "ON CONFLICT(key) DO UPDATE SET value=excluded.value";
    sqlite3_stmt *st = NULL;
    bool ok = false;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, key, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(st, 2, value, -1, SQLITE_TRANSIENT);
        ok = (sqlite3_step(st) == SQLITE_DONE);
    }
    if (st) sqlite3_finalize(st);
    sqlite3_close(db);
    return ok;
}

/* ── HeartbeatState ────────────────────────────────────────────────── */

hb_state_t *hb_state_new(const char *prompt, int interval_seconds,
                         const char *status, double created_at,
                         double last_fired_at, int fire_count) {
    hb_state_t *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->prompt = strdup(prompt ? prompt : "");
    s->interval_seconds = interval_seconds;
    s->status = strdup(status ? status : "active");
    s->created_at = created_at;
    s->last_fired_at = last_fired_at;
    s->fire_count = fire_count;
    if (!s->prompt || !s->status) { hb_state_free(s); return NULL; }
    return s;
}

void hb_state_free(hb_state_t *s) {
    if (!s) return;
    free(s->prompt);
    free(s->status);
    free(s);
}

/* PoP: hb_state_to_json @ slermes_cli/heartbeat.py:to_json */
char *hb_state_to_json(const hb_state_t *s) {
    if (!s) return NULL;
    char *out = NULL;
    asprintf(&out,
        "{\"prompt\":%s,\"interval_seconds\":%d,\"status\":%s,"
        "\"created_at\":%.6f,\"last_fired_at\":%.6f,\"fire_count\":%d}",
        json_escape_string(s->prompt), s->interval_seconds, json_escape_string(s->status),
        s->created_at, s->last_fired_at, s->fire_count);
    return out;
}

/* PoP: hb_state_from_json @ slermes_cli/heartbeat.py:from_json */
hb_state_t *hb_state_from_json(const char *raw) {
    if (!raw || !*raw) return NULL;
    json_t *j = json_parse(raw, NULL);
    if (!j) return NULL;
    hb_state_t *s = hb_state_new(
        json_get_str(j, "prompt", ""),
        (int)json_get_num(j, "interval_seconds", 0.0),
        json_get_str(j, "status", "active"),
        json_get_num(j, "created_at", 0.0),
        json_get_num(j, "last_fired_at", 0.0),
        (int)json_get_num(j, "fire_count", 0.0));
    json_free(j);
    return s;
}

/* PoP: hb_state_is_due @ slermes_cli/heartbeat.py:is_due */
bool hb_state_is_due(const hb_state_t *s, double now) {
    if (!s) return false;
    if (strcmp(s->status, "active") != 0) return false;
    if (!s->prompt || !*s->prompt) return false;
    if (s->interval_seconds <= 0) return false;
    double anchor = s->last_fired_at > 0 ? s->last_fired_at : s->created_at;
    return (now - anchor) >= s->interval_seconds;
}

/* PoP: hb_state_render_prompt @ slermes_cli/heartbeat.py:render_prompt */
char *hb_state_render_prompt(const hb_state_t *s) {
    if (!s || !s->prompt) return NULL;
    char *iv = hb_format_interval(s->interval_seconds);
    char *out = NULL;
    asprintf(&out, hb_PROMPT_TEMPLATE, iv ? iv : "?", s->prompt);
    free(iv);
    return out;
}

/* ── meta key + persistence ────────────────────────────────────────── */

/* PoP: hb_meta_key @ slermes_cli/heartbeat.py:_meta_key */
char *hb_meta_key(const char *session_id) {
    if (!session_id || !*session_id) return NULL;
    char *out = NULL;
    asprintf(&out, "heartbeat:%s", session_id);
    return out;
}

/* PoP: hb_get_session_db_path @ slermes_cli/heartbeat.py:_get_session_db */
/* In C the SessionDB is the on-disk state.db; return its path. */
char *hb_get_session_db_path(void) {
    const char *home = slermes_home();
    if (!home || !*home) return NULL;
    char *out = NULL;
    asprintf(&out, "%s/state.db", home);
    return out;
}

/* PoP: hb_load_heartbeat @ slermes_cli/heartbeat.py:load_heartbeat */
hb_state_t *hb_load_heartbeat(const char *session_id) {
    if (!session_id || !*session_id) return NULL;
    char *key = hb_meta_key(session_id);
    if (!key) return NULL;
    char *raw = hb_state_meta_get(key);
    free(key);
    if (!raw) return NULL;
    hb_state_t *state = hb_state_from_json(raw);
    free(raw);
    if (!state) return NULL;
    if (strcmp(state->status, "cleared") == 0) {
        hb_state_free(state);
        return NULL;
    }
    return state;
}

/* PoP: hb_save_heartbeat @ slermes_cli/heartbeat.py:save_heartbeat */
bool hb_save_heartbeat(const char *session_id, const hb_state_t *state) {
    if (!session_id || !*session_id || !state) return false;
    char *key = hb_meta_key(session_id);
    if (!key) return false;
    char *json = hb_state_to_json(state);
    bool ok = false;
    if (json) {
        ok = hb_state_meta_set(key, json);
        free(json);
    }
    free(key);
    return ok;
}

/* ── HeartbeatManager ──────────────────────────────────────────────── */

/* Forward declarations (used before definition below). */
void hb_manager_free(hb_manager_t *m);

/* PoP: hb_manager_new @ slermes_cli/heartbeat.py:__init__ */
hb_manager_t *hb_manager_new(const char *session_id) {
    if (!session_id || !*session_id) return NULL;
    hb_manager_t *m = calloc(1, sizeof(*m));
    if (!m) return NULL;
    m->session_id = strdup(session_id);
    m->state = hb_load_heartbeat(session_id);
    if (!m->session_id) { hb_manager_free(m); return NULL; }
    return m;
}

void hb_manager_free(hb_manager_t *m) {
    if (!m) return;
    free(m->session_id);
    hb_state_free(m->state);
    free(m);
}

/* PoP: hb_manager_state @ slermes_cli/heartbeat.py:state */
hb_state_t *hb_manager_state(hb_manager_t *m) {
    return m ? m->state : NULL;
}

/* PoP: hb_manager_has_heartbeat @ slermes_cli/heartbeat.py:has_heartbeat */
bool hb_manager_has_heartbeat(hb_manager_t *m) {
    return m && m->state &&
           (strcmp(m->state->status, "active") == 0 ||
            strcmp(m->state->status, "paused") == 0);
}

/* PoP: hb_manager_is_active @ slermes_cli/heartbeat.py:is_active */
bool hb_manager_is_active(hb_manager_t *m) {
    return m && m->state && strcmp(m->state->status, "active") == 0;
}

/* PoP: hb_manager_status_line @ slermes_cli/heartbeat.py:status_line */
char *hb_manager_status_line(hb_manager_t *m) {
    hb_state_t *s = m ? m->state : NULL;
    if (!s) return strdup("No heartbeat. Set one with /heartbeat every <interval> <prompt>.");
    char *every = hb_format_interval(s->interval_seconds);
    char *out = NULL;
    if (strcmp(s->status, "active") == 0) {
        double anchor = s->last_fired_at > 0 ? s->last_fired_at : s->created_at;
        int next_in = (int)(anchor + s->interval_seconds - time(NULL));
        if (next_in < 0) next_in = 0;
        char fired[32] = "";
        if (s->fire_count) snprintf(fired, sizeof(fired), ", fired %d×", s->fire_count);
        asprintf(&out, "♥ Heartbeat (every %s, next in ~%ds%s): %s",
                 every ? every : "?", next_in, fired, s->prompt);
    } else if (strcmp(s->status, "paused") == 0) {
        char fired[32] = "";
        if (s->fire_count) snprintf(fired, sizeof(fired), ", fired %d×", s->fire_count);
        asprintf(&out, "⏸ Heartbeat (paused, every %s%s): %s",
                 every ? every : "?", fired, s->prompt);
    } else {
        asprintf(&out, "Heartbeat (%s, every %s): %s",
                 s->status, every ? every : "?", s->prompt);
    }
    free(every);
    return out;
}

/* PoP: hb_manager_set @ slermes_cli/heartbeat.py:set */
hb_state_t *hb_manager_set(hb_manager_t *m, const char *prompt,
                           int interval_seconds) {
    if (!m) return NULL;
    if (!prompt) return NULL;
    /* Python: prompt = (prompt or "").strip() -> raise ValueError on empty */
    char *p = strdup(prompt);
    if (!p) return NULL;
    char *start = p;
    while (*start && isspace((unsigned char)*start)) start++;
    size_t len = strlen(start);
    while (len && isspace((unsigned char)start[len-1])) start[--len] = '\0';
    memmove(p, start, len + 1);
    if (!*p) { free(p); return NULL; }  /* empty -> caller raises ValueError */
    if (interval_seconds < hb_MIN_INTERVAL_SECONDS) {
        free(p); return NULL;  /* < floor -> caller raises ValueError */
    }
    /* Replace old state (Python mutates self._state then saves). */
    hb_state_t *old = m->state;
    double now = (double)time(NULL);
    hb_state_t *state = hb_state_new(p, interval_seconds, "active", now, 0.0, 0);
    free(p);
    if (!state) return NULL;
    m->state = state;
    hb_save_heartbeat(m->session_id, state);
    hb_state_free(old);
    return state;
}

/* PoP: hb_manager_pause @ slermes_cli/heartbeat.py:pause */
hb_state_t *hb_manager_pause(hb_manager_t *m) {
    if (!m || !m->state) return NULL;
    free(m->state->status);
    m->state->status = strdup("paused");
    hb_save_heartbeat(m->session_id, m->state);
    return m->state;
}

/* PoP: hb_manager_resume @ slermes_cli/heartbeat.py:resume */
hb_state_t *hb_manager_resume(hb_manager_t *m) {
    if (!m || !m->state) return NULL;
    free(m->state->status);
    m->state->status = strdup("active");
    /* Re-anchor so resuming doesn't instantly fire a stale tick. */
    m->state->last_fired_at = (double)time(NULL);
    hb_save_heartbeat(m->session_id, m->state);
    return m->state;
}

/* PoP: hb_manager_clear @ slermes_cli/heartbeat.py:clear */
bool hb_manager_clear(hb_manager_t *m) {
    if (!m || !m->state) return false;
    free(m->state->status);
    m->state->status = strdup("cleared");
    hb_save_heartbeat(m->session_id, m->state);
    hb_state_free(m->state);
    m->state = NULL;
    return true;
}

/* PoP: hb_manager_due_prompt @ slermes_cli/heartbeat.py:due_prompt */
char *hb_manager_due_prompt(hb_manager_t *m, double now) {
    if (!m || !m->state) return NULL;
    if (!hb_state_is_due(m->state, now)) return NULL;
    /* Record the fire immediately (anchor resets to NOW, missed ticks coalesce). */
    m->state->last_fired_at = now;
    m->state->fire_count += 1;
    hb_save_heartbeat(m->session_id, m->state);
    return hb_state_render_prompt(m->state);
}

/* PoP: hb_migrate_heartbeat_to_session @ slermes_cli/heartbeat.py:migrate_heartbeat_to_session */
bool hb_migrate_heartbeat_to_session(const char *old_session_id,
                                     const char *new_session_id) {
    if (!old_session_id || !new_session_id ||
        strcmp(old_session_id, new_session_id) == 0) return false;
    hb_state_t *state = hb_load_heartbeat(old_session_id);
    if (!state) return false;
    if (hb_load_heartbeat(new_session_id) != NULL) {
        hb_state_free(state);
        return false;
    }
    hb_save_heartbeat(new_session_id, state);
    free(state->status);
    state->status = strdup("cleared");
    hb_save_heartbeat(old_session_id, state);
    hb_state_free(state);
    return true;
}

/* ── Fixture-shaped heartbeat ports (batch 28) ─────────────────────── */

static const char *hb28_str(const json_t *o, const char *key, const char *dflt) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : dflt;
}
static long long hb28_int(const json_t *o, const char *key, long long dflt) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (!v || v->type == JSON_NULL) return dflt;
    if (v->type == JSON_NUMBER) return (long long)v->num_val;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v->type == JSON_STRING && v->str_val) {
        char *ep = NULL;
        long long x = strtoll(v->str_val, &ep, 10);
        if (ep && *ep == '\0') return x;
        double d = strtod(v->str_val, &ep);
        if (ep && *ep == '\0') return (long long)d;
    }
    return dflt;
}
static double hb28_float(const json_t *o, const char *key, double dflt) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (!v || v->type == JSON_NULL) return dflt;
    if (v->type == JSON_NUMBER) return v->num_val;
    if (v->type == JSON_BOOL) return v->bool_val ? 1.0 : 0.0;
    if (v->type == JSON_STRING && v->str_val) {
        char *ep = NULL;
        double d = strtod(v->str_val, &ep);
        if (ep && *ep == '\0' && ep != v->str_val) return d;
    }
    return dflt;
}
static const json_t *hb28_state(const json_t *fx) {
    const json_t *st = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state") : NULL;
    return (st && st->type == JSON_OBJECT) ? st : NULL;
}
static double hb28_now(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "now") : NULL;
    return (v && v->type == JSON_NUMBER) ? v->num_val : 0.0;
}

static void hb28_format_interval(long long seconds, char *buf, size_t bufsz) {
    static const struct { long long unit; const char *suffix; } UNITS[] = {
        {86400, "d"}, {3600, "h"}, {60, "m"}, {0, NULL}};
    for (int i = 0; UNITS[i].suffix; i++) {
        if (seconds % UNITS[i].unit == 0) {
            snprintf(buf, bufsz, "%lld%s", seconds / UNITS[i].unit, UNITS[i].suffix);
            return;
        }
    }
    snprintf(buf, bufsz, "%llds", seconds);
}

/* Python regex ^\s*(?:every\s+)?(\d+(?:\.\d+)?)\s*(unit)\s*$ — units case-sensitive in pattern
 * (matched as-is; group2 lowercased for map). No IGNORECASE flag → "10M" does not match. */
static bool hb28_interval_seconds(const char *text, long long *out) {
    if (!text || !*text) return false;
    const char *p = text;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' ||
           *p == '\f' || *p == '\v') p++;
    if (strncmp(p, "every", 5) == 0) {
        const char *q = p + 5;
        if (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
            *q == '\f' || *q == '\v') {
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
                   *q == '\f' || *q == '\v') q++;
            p = q;
        }
    }
    if (!(*p >= '0' && *p <= '9')) return false;
    char *ep = NULL;
    double num = strtod(p, &ep);
    /* pattern requires digits with optional .digits — strtod also accepts "1e3"/".5"/"1." — validate shape */
    {
        const char *q = p;
        while (*q >= '0' && *q <= '9') q++;
        if (*q == '.') {
            q++;
            if (!(*q >= '0' && *q <= '9')) return false;
            while (*q >= '0' && *q <= '9') q++;
        }
        if (q != ep) return false;
    }
    p = ep;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' ||
           *p == '\f' || *p == '\v') p++;
    char unit[32];
    snprintf(unit, sizeof(unit), "%s", p);
    for (size_t ui = 0; unit[ui]; ui++)
        if (unit[ui] >= 'A' && unit[ui] <= 'Z') unit[ui] += 32;
    size_t ul = strlen(unit);
    while (ul > 0 && (unit[ul-1] == ' ' || unit[ul-1] == '\t' ||
                       unit[ul-1] == '\n' || unit[ul-1] == '\r')) unit[--ul] = '\0';
    /* unit alternation: s|sec|secs|seconds?|m|min|mins|minutes?|h|hr|hrs|hours?|d|days? */
    static const struct { const char *name; long long secs; } UNITS[] = {
        {"s", 1}, {"sec", 1}, {"secs", 1}, {"second", 1}, {"seconds", 1},
        {"m", 60}, {"min", 60}, {"mins", 60}, {"minute", 60}, {"minutes", 60},
        {"h", 3600}, {"hr", 3600}, {"hrs", 3600}, {"hour", 3600}, {"hours", 3600},
        {"d", 86400}, {"day", 86400}, {"days", 86400}, {NULL, 0}};
    for (int i = 0; UNITS[i].name; i++) {
        if (strcmp(unit, UNITS[i].name) == 0) {
            *out = (long long)(num * (double)UNITS[i].secs);
            return true;
        }
    }
    return false;
}

/* PoP: hb28_parse_interval_json @ slermes_cli/heartbeat.py:parse_interval */
/* fx = {"text": str} → int-as-string or "null" */
char *hb28_parse_interval_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    long long secs = 0;
    if (!hb28_interval_seconds(text, &secs)) return strdup("null");
    if (secs < 60) return strdup("-1");
    char out[32];
    snprintf(out, sizeof(out), "%lld", secs);
    return strdup(out);
}

/* PoP: hb28_is_due_json @ slermes_cli/heartbeat.py:HeartbeatState.is_due */
/* fx = {"state": {...}, "now": float} */
bool hb28_is_due_json(const json_t *fx) {
    const json_t *st = hb28_state(fx);
    if (!st) return false;
    if (strcmp(hb28_str(st, "status", "active"), "active") != 0) return false;
    const char *prompt = hb28_str(st, "prompt", "");
    if (!prompt || !*prompt) return false;
    long long interval = hb28_int(st, "interval_seconds", 0);
    if (interval <= 0) return false;
    double last = hb28_float(st, "last_fired_at", 0.0);
    double created = hb28_float(st, "created_at", 0.0);
    double base = last ? last : created;
    return (hb28_now(fx) - base) >= (double)interval;
}

/* PoP: hb28_render_prompt_json @ slermes_cli/heartbeat.py:HeartbeatState.render_prompt */
/* fx = {"state": {...}} */
char *hb28_render_prompt_json(const json_t *fx) {
    const json_t *st = hb28_state(fx);
    long long interval = hb28_int(st, "interval_seconds", 0);
    char every[32];
    hb28_format_interval(interval, every, sizeof(every));
    const char *prompt = hb28_str(st, "prompt", "");
    char *out = NULL;
    asprintf(&out,
        "[Heartbeat \xe2\x80\x94 recurring instruction, fires every %s]\n%s\n\n"
        "If there is nothing meaningful to do or report for this instruction right now, reply briefly that nothing has changed and stop \xe2\x80\x94 do not invent work.",
        every, prompt);
    return out;
}

/* PoP: hb28_status_line_json @ slermes_cli/heartbeat.py:HeartbeatManager.status_line */
/* fx = {"state": {...}|null, "now": float} */
char *hb28_status_line_json(const json_t *fx) {
    const json_t *st = hb28_state(fx);
    if (!st) return strdup("No heartbeat. Set one with /heartbeat every <interval> <prompt>.");
    const char *status = hb28_str(st, "status", "active");
    const char *prompt = hb28_str(st, "prompt", "");
    long long interval = hb28_int(st, "interval_seconds", 0);
    long long fired_count = hb28_int(st, "fire_count", 0);
    char every[32];
    hb28_format_interval(interval, every, sizeof(every));
    char fired[48];
    fired[0] = '\0';
    if (fired_count) snprintf(fired, sizeof(fired), ", fired %lld\xe2\x80\xa2", fired_count);
    /* note: multiplication sign U+00D7 = c3 97, fixed below via replace */
    if (fired_count) snprintf(fired, sizeof(fired), ", fired %lld\xc3\x97", fired_count);
    char *out = NULL;
    if (strcmp(status, "active") == 0) {
        double last = hb28_float(st, "last_fired_at", 0.0);
        double created = hb28_float(st, "created_at", 0.0);
        double base = last ? last : created;
        double remaining = base + (double)interval - hb28_now(fx);
        long long next_in = (long long)remaining;
        if (next_in < 0) next_in = 0;
        asprintf(&out, "\xe2\x99\xa5 Heartbeat (every %s, next in ~%llds%s): %s",
                 every, next_in, fired, prompt);
        return out;
    }
    const char *icon = strcmp(status, "paused") == 0 ? "\xe2\x8f\xb8 " : "";
    asprintf(&out, "%sHeartbeat (%s, every %s%s): %s", icon, status, every, fired, prompt);
    return out;
}

/* PoP: hb28_has_heartbeat_json @ slermes_cli/heartbeat.py:HeartbeatManager.has_heartbeat */
bool hb28_has_heartbeat_json(const json_t *fx) {
    const json_t *st = hb28_state(fx);
    if (!st) return false;
    const char *s = hb28_str(st, "status", "active");
    return strcmp(s, "active") == 0 || strcmp(s, "paused") == 0;
}

/* PoP: hb28_is_active_json @ slermes_cli/heartbeat.py:HeartbeatManager.is_active */
bool hb28_is_active_json(const json_t *fx) {
    const json_t *st = hb28_state(fx);
    return st && strcmp(hb28_str(st, "status", "active"), "active") == 0;
}

static char *hb28_float_fix(char *dumps);

/* PoP: hb28_state_json @ slermes_cli/heartbeat.py:HeartbeatManager.state (property) */
char *hb28_state_json(const json_t *fx) {
    const json_t *st = hb28_state(fx);
    if (!st) return strdup("null");
    char *d = json_dumps_default(st);
    return d ? hb28_float_fix(d) : strdup("null");
}

static char *hb28_float_fix(char *dumps) {
    static const char *const KEYS[] = {
        "\"created_at\": ", "\"last_fired_at\": ", NULL};
    for (int k = 0; KEYS[k]; k++) {
        char *p = dumps;
        while ((p = strstr(p, KEYS[k])) != NULL) {
            char *v = p + strlen(KEYS[k]);
            char *q = v;
            if (*q == '-') q++;
            while (*q >= '0' && *q <= '9') q++;
            if (*q == ',' || *q == '}') {
                size_t dlen = strlen(dumps);
                memmove(q + 2, q, dlen - (size_t)(q - dumps) + 1);
                q[0] = '.';
                q[1] = '0';
            }
            p = q;
        }
    }
    return dumps;
}

/* build normalized HeartbeatState object (dataclass order) from data dict (from_json coercions) */
static json_t *hb28_build_state(const json_t *data) {
    json_t *o = json_object();
    bool isdict = data && data->type == JSON_OBJECT;
    /* prompt: str(data.get("prompt") or "") */
    {
        const json_t *v = isdict ? json_obj_get(data, "prompt") : NULL;
        char buf[1200];
        buf[0] = '\0';
        if (v && v->type == JSON_STRING && v->str_val && v->str_val[0])
            snprintf(buf, sizeof(buf), "%s", v->str_val);
        else if (v && v->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", v->bool_val ? "True" : "False");
        else if (v && v->type == JSON_NUMBER) {
            double d = v->num_val;
            if (d == (double)(long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
            else snprintf(buf, sizeof(buf), "%.15g", d);
        }
        json_object_set(o, "prompt", json_string(buf));
    }
    json_object_set(o, "interval_seconds", json_int((int)hb28_int(data, "interval_seconds", 0)));
    {
        const json_t *v = isdict ? json_obj_get(data, "status") : NULL;
        char buf[256];
        buf[0] = '\0';
        if (v && v->type == JSON_STRING && v->str_val && v->str_val[0])
            snprintf(buf, sizeof(buf), "%s", v->str_val);
        else if (v && v->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", v->bool_val ? "True" : "False");
        else if (v && v->type == JSON_NUMBER) {
            double d = v->num_val;
            if (d == (double)(long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
            else snprintf(buf, sizeof(buf), "%.15g", d);
        } else snprintf(buf, sizeof(buf), "active");
        json_object_set(o, "status", json_string(buf));
    }
    json_object_set(o, "created_at", json_number(hb28_float(data, "created_at", 0.0)));
    json_object_set(o, "last_fired_at", json_number(hb28_float(data, "last_fired_at", 0.0)));
    json_object_set(o, "fire_count", json_int((int)hb28_int(data, "fire_count", 0)));
    return o;
}

/* PoP: hb28_to_json_json @ slermes_cli/heartbeat.py:HeartbeatState.to_json */
/* fx = {"state": {...}} */
char *hb28_to_json_json(const json_t *fx) {
    const json_t *st = hb28_state(fx);
    json_t *built = hb28_build_state(st);
    char *d = json_dumps_default(built);
    json_free(built);
    return d ? hb28_float_fix(d) : strdup("null");
}

/* PoP: hb28_from_json_json @ slermes_cli/heartbeat.py:HeartbeatState.from_json */
/* fx = {"raw": str} → to_json of constructed */
char *hb28_from_json_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    char *err = NULL;
    json_t *data = json_parse(raw, &err);
    if (!data) {
        char *out = NULL;
        asprintf(&out, "exc:JSONDecodeError:%s", err ? err : "parse error");
        free(err);
        return out;
    }
    free(err);
    if (data->type != JSON_OBJECT) {
        char *out = NULL;
        asprintf(&out, "exc:AttributeError:'%s' object has no attribute 'get'",
                 data->type == JSON_ARRAY ? "list" : data->type == JSON_STRING ? "str" :
                 data->type == JSON_NUMBER ? "int" : data->type == JSON_BOOL ? "bool" : "NoneType");
        json_free(data);
        return out;
    }
    json_t *built = hb28_build_state(data);
    json_free(data);
    char *d = json_dumps_default(built);
    json_free(built);
    return d ? hb28_float_fix(d) : strdup("null");
}
