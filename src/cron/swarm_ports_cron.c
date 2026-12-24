/*
 * swarm_ports_cron.c — C11 ports of fourteen pure helpers from the cron
 * package: execution/incident row lookups, the terminal-row prune, the
 * delivery-queue and notepad/suggestions file paths, tick backoff, the
 * notify/lane/seed delivery decisions, blueprint→job-spec mapping and the two
 * lifecycle guard budget helpers.
 *
 * Purity contract. Every function here is values-in/values-out. Where the
 * original opened a sqlite connection (executions.py, incidents.py,
 * delivery_queue.py) the row set is handed in as a JSON array and the result
 * is a JSON document; where the original resolved the home directory the
 * caller passes it in (slermes_home() reads SLERMES_HOME / ~/.slermes — that
 * env read stays at the call site). The one syscall left inside is getcwd(3),
 * used to make a relative home absolute the way Path.resolve() does; symlink
 * resolution is deliberately not attempted here (it needs stat calls per
 * component) and is documented per function.
 *
 * Ownership: every char * returned is malloc'd; "null" is the JSON text for a
 * None result. char ** row arrays are never returned.
 */
#include "slermes_json.h"
#include "slermes_py_helpers.h"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ------------------------------------------------------------------ */
/* local primitives                                                    */
/* ------------------------------------------------------------------ */

static char *spc_dup(const char *s) { return slermes_strdup(s); }

static char *spc_dup_or_empty(const char *s) { return slermes_strdup_or_empty(s); }

static bool spc_streq(const char *a, const char *b) {
    return a && b && strcmp(a, b) == 0;
}

static bool spc_blank(const char *s) {
    if (!s) return true;
    for (; *s; s++)
        if (!isspace((unsigned char)*s)) return false;
    return true;
}

/* Python str() of a JSON value, for id matching and lane truthiness. */
static char *spc_str_of(const json_t *v) {
    if (!v || v->type == JSON_NULL) return spc_dup("None");
    switch (v->type) {
        case JSON_STRING:
            return spc_dup(v->str_val ? v->str_val : "");
        case JSON_BOOL:
            return spc_dup(v->bool_val ? "True" : "False");
        case JSON_NUMBER: {
            char buf[64];
            if (v->num_val == (double)(long long)v->num_val)
                snprintf(buf, sizeof buf, "%lld", (long long)v->num_val);
            else if (!json_float_repr(v->num_val, buf, sizeof buf))
                snprintf(buf, sizeof buf, "%.17g", v->num_val);
            return spc_dup(buf);
        }
        default: {
            char *text = json_serialize(v);
            return text ? text : spc_dup("");
        }
    }
}

/* A deep copy of obj[key], or JSON null when the key is absent. */
static json_t *spc_field(const json_t *obj, const char *key) {
    json_t *v = obj ? json_obj_get(obj, key) : NULL;
    if (!v) return json_new_null();
    return json_copy(v);
}

/* Python truthiness of a JSON node (NULL counts as None). */
static bool spc_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return false;
    switch (v->type) {
        case JSON_BOOL: return v->bool_val;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
        case JSON_ARRAY:
        case JSON_OBJECT: return json_len(v) > 0;
        default: return false;
    }
}

/* ------------------------------------------------------------------ */
/* path composition (Python Path(home).resolve() / "cron" / name)      */
/* ------------------------------------------------------------------ */

static char *spc_join3(const char *a, const char *b, const char *c) {
    size_t na = a ? strlen(a) : 0, nb = b ? strlen(b) : 0, nc = c ? strlen(c) : 0;
    char *out = malloc(na + nb + nc + 1);
    if (!out) return NULL;
    if (na) memcpy(out, a, na);
    if (nb) memcpy(out + na, b, nb);
    if (nc) memcpy(out + na + nb, c, nc);
    out[na + nb + nc] = '\0';
    return out;
}

/* Lexical absolute-path normalisation: collapse repeated '/', drop ".",
 * fold ".." (clamped at the root, as posixpath does), drop a trailing '/'. */
static char *spc_path_normalise(const char *path) {
    if (!path || !*path) return NULL;
    size_t len = strlen(path);
    char *out = malloc(len + 2);
    if (!out) return NULL;
    size_t *ends = malloc((len / 2 + 2) * sizeof(size_t));
    if (!ends) { free(out); return NULL; }

    size_t o = 0, depth = 0;
    out[o++] = '/';
    const char *p = path;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *seg = p;
        while (*p && *p != '/') p++;
        size_t sl = (size_t)(p - seg);
        if (sl == 1 && seg[0] == '.') continue;
        if (sl == 2 && seg[0] == '.' && seg[1] == '.') {
            if (depth > 0) {
                depth--;
                o = depth > 0 ? ends[depth - 1] : 1;
            }
            continue;
        }
        if (o > 1) out[o++] = '/';
        memcpy(out + o, seg, sl);
        o += sl;
        ends[depth++] = o;
    }
    out[o] = '\0';
    free(ends);
    if (o == 0) {
        out[0] = '/';
        out[1] = '\0';
    }
    return out;
}

/* Absolute form of `home`: relative input is anchored at the cwd, like
 * Path.resolve(). Symlinks and ".." across a symlink are not followed. */
static char *spc_abs(const char *home) {
    if (!home || !*home) return NULL;
    if (home[0] == '/') return spc_path_normalise(home);
    char cwd[PATH_MAX];
    if (!getcwd(cwd, sizeof cwd)) return NULL;
    char *joined = spc_join3(cwd, "/", home);
    if (!joined) return NULL;
    char *norm = spc_path_normalise(joined);
    free(joined);
    return norm;
}

/* NOTEPAD_FILE / SUGGESTIONS_FILE / DELIVERY_DB style override first, then
 * <home>/cron/<name>. The override is returned untouched: the Python branch
 * returns the configured Path as-is, without resolve(). */
static char *spc_cron_under_home(const char *home, const char *override_path,
                                 const char *name) {
    if (override_path && *override_path) return spc_dup(override_path);
    char *root = spc_abs(home);
    if (!root) return NULL;
    bool at_root = strcmp(root, "/") == 0;
    char *out = spc_join3(at_root ? "" : root, "/cron/", name);
    free(root);
    return out;
}

/* ------------------------------------------------------------------ */
/* cron/executions.py: get_execution                                   */
/* ------------------------------------------------------------------ */

/* PoP: cc1452_get_execution_json @ cron/executions.py:get_execution */
/* One exact execution attempt: the first row in `rows` whose "id" is
 * str(execution_id), serialised; "null" when absent. `rows` is the result of
 * `SELECT * FROM executions WHERE id=?` — the query and the transaction stay
 * with the caller (executions.c owns the connection). */
char *cc1452_get_execution_json(const json_t *rows, const char *execution_id) {
    char *want = spc_dup_or_empty(execution_id);
    if (!want) return NULL;
    char *out = NULL;

    if (rows && rows->type == JSON_ARRAY) {
        size_t n = json_len(rows);
        for (size_t i = 0; i < n && !out; i++) {
            json_t *row = json_get(rows, i);
            if (!row || row->type != JSON_OBJECT) continue;
            char *id = spc_str_of(json_obj_get(row, "id"));
            if (id && spc_streq(id, want)) {
                json_t *copy = json_copy(row);
                if (copy) {
                    out = json_serialize(copy);
                    json_free(copy);
                }
            }
            free(id);
        }
    }
    free(want);
    return out ? out : spc_dup("null");
}

/* PoP: cc1506_get_incident_json @ cron/incidents.py:get_incident */
/* Same contract as cc1452_get_execution_json over `SELECT * FROM
 * cron_incidents WHERE id=?`; "null" when the incident is absent. */
char *cc1506_get_incident_json(const json_t *rows, const char *incident_id) {
    char *want = spc_dup_or_empty(incident_id);
    if (!want) return NULL;
    char *out = NULL;

    if (rows && rows->type == JSON_ARRAY) {
        size_t n = json_len(rows);
        for (size_t i = 0; i < n && !out; i++) {
            json_t *row = json_get(rows, i);
            if (!row || row->type != JSON_OBJECT) continue;
            char *id = spc_str_of(json_obj_get(row, "id"));
            if (id && spc_streq(id, want)) {
                json_t *copy = json_copy(row);
                if (copy) {
                    out = json_serialize(copy);
                    json_free(copy);
                }
            }
            free(id);
        }
    }
    free(want);
    return out ? out : spc_dup("null");
}

/* ------------------------------------------------------------------ */
/* cron/executions.py: latest_execution                                */
/* ------------------------------------------------------------------ */

/* PoP: latest_execution @ cron/executions.py:latest_execution */
/* rows[0] of list_executions(job_id=..., limit=1), or "null". The job filter
 * and the ORDER BY live in list_executions; this only takes the head. */
char *latest_execution(const json_t *rows) {
    if (!rows || rows->type != JSON_ARRAY || json_len(rows) == 0)
        return spc_dup("null");
    json_t *first = json_get(rows, 0);
    if (!first) return spc_dup("null");
    json_t *copy = json_copy(first);
    if (!copy) return NULL;
    char *out = json_serialize(copy);
    json_free(copy);
    return out ? out : spc_dup("null");
}

/* ------------------------------------------------------------------ */
/* cron/executions.py: _prune_unlocked                                 */
/* ------------------------------------------------------------------ */

/* The module constant the Python delete binds as OFFSET. */
#define SPC_MAX_TERMINAL_EXECUTIONS 1000L

static bool spc_terminal_status(const json_t *row) {
    static const char *const TERMINAL[] = {
        "completed", "failed", "unknown", "cancelled", "missed", NULL
    };
    const char *s = json_get_str(row, "status", "");
    for (size_t i = 0; TERMINAL[i]; i++)
        if (strcmp(s, TERMINAL[i]) == 0) return true;
    return false;
}

static bool spc_read_int(const char **p, int digits, int *out) {
    int v = 0;
    for (int i = 0; i < digits; i++) {
        if ((**p) < '0' || (**p) > '9') return false;
        v = v * 10 + (**p - '0');
        (*p)++;
    }
    *out = v;
    return true;
}

/* Days since 1970-01-01 from a civil date (Hinnant's algorithm). */
static long spc_days_from_civil(int y, int m, int d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097L + (long)doe - 719468L;
}

/* The value julianday() would produce for a text timestamp, as epoch seconds.
 * Accepts "YYYY-MM-DD", "YYYY-MM-DD HH:MM[:SS[.frac]]" and the ISO "T"/"Z"
 * forms with a trailing ±HH:MM offset; anything else has no julianday (False),
 * which sorts last under DESC exactly as SQL's NULL does. */
static bool spc_timestamp(const char *text, double *out) {
    if (!text) return false;
    const char *p = text;
    while (*p == ' ' || *p == '\t') p++;

    int y, mo, d, h = 0, mi = 0, s = 0;
    double frac = 0.0;
    if (!spc_read_int(&p, 4, &y)) return false;
    if (*p++ != '-') return false;
    if (!spc_read_int(&p, 2, &mo)) return false;
    if (*p++ != '-') return false;
    if (!spc_read_int(&p, 2, &d)) return false;
    if (mo < 1 || mo > 12 || d < 1 || d > 31) return false;

    if (*p == 'T' || *p == 't' || *p == ' ') {
        p++;
        if (!spc_read_int(&p, 2, &h)) return false;
        if (*p++ != ':') return false;
        if (!spc_read_int(&p, 2, &mi)) return false;
        if (*p == ':') {
            p++;
            if (!spc_read_int(&p, 2, &s)) return false;
            if (*p == '.') {
                double scale = 0.1;
                p++;
                while (*p >= '0' && *p <= '9') {
                    frac += (*p - '0') * scale;
                    scale /= 10.0;
                    p++;
                }
            }
        }
        if (h > 23 || mi > 59 || s > 60) return false;
    }

    long offset = 0;
    if (*p == 'Z' || *p == 'z') {
        p++;
    } else if (*p == '+' || *p == '-') {
        int sign = (*p == '-') ? -1 : 1, oh, om = 0;
        p++;
        if (!spc_read_int(&p, 2, &oh)) return false;
        if (*p == ':') {
            p++;
            if (!spc_read_int(&p, 2, &om)) return false;
        }
        offset = sign * (long)(oh * 3600 + om * 60);
    }
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '\0') return false;

    double secs = (double)spc_days_from_civil(y, mo, d) * 86400.0
                  + (double)(h * 3600 + mi * 60 + s) + frac - (double)offset;
    *out = secs;
    return true;
}

typedef struct {
    size_t idx;
    bool   has_fin;
    double fin;
    bool   has_claimed;
    double claimed;
    const char *fin_text;
    const char *claimed_text;
    const char *id_text;
} spc_term_row;

/* DESC ordering of one key: a present value outranks an absent one (SQL puts
 * NULL last under DESC), and absent-vs-absent falls through to the raw text
 * comparison the next ORDER BY term performs. */
static int spc_desc_key(bool ah, double av, bool bh, double bv,
                        const char *at, const char *bt) {
    if (ah && bh) {
        if (av > bv) return -1;
        if (av < bv) return 1;
        return 0;
    }
    if (ah != bh) return ah ? -1 : 1;
    int c = strcmp(at ? at : "", bt ? bt : "");
    return c > 0 ? -1 : (c < 0 ? 1 : 0);
}

/* ORDER BY julianday(finished_at) DESC, finished_at DESC,
 * julianday(claimed_at) DESC, claimed_at DESC, id DESC */
static int spc_term_cmp(const void *pa, const void *pb) {
    const spc_term_row *a = pa, *b = pb;
    int c = spc_desc_key(a->has_fin, a->fin, b->has_fin, b->fin,
                         a->fin_text, b->fin_text);
    if (c) return c;
    c = spc_desc_key(a->has_claimed, a->claimed, b->has_claimed, b->claimed,
                     a->claimed_text, b->claimed_text);
    if (c) return c;
    c = strcmp(a->id_text ? a->id_text : "", b->id_text ? b->id_text : "");
    return c > 0 ? -1 : (c < 0 ? 1 : 0);
}

static void spc_fill_term_row(spc_term_row *t, const json_t *row, size_t idx) {
    memset(t, 0, sizeof *t);
    t->idx = idx;
    t->fin_text = json_get_str(row, "finished_at", NULL);
    t->claimed_text = json_get_str(row, "claimed_at", NULL);
    t->id_text = json_get_str(row, "id", NULL);
    t->has_fin = spc_timestamp(t->fin_text, &t->fin);
    t->has_claimed = spc_timestamp(t->claimed_text, &t->claimed);
}

/* PoP: _prune_unlocked @ cron/executions.py:_prune_unlocked */
/* In-memory twin of the DELETE: among terminal rows, keep the newest
 * max(0, max_terminal) by finished_at/claimed_at/id (all DESC) and drop the
 * rest; non-terminal rows are untouched and surviving rows keep their original
 * order, as a DELETE leaves the table's row order alone. `max_terminal` is the
 * module constant (SPC_MAX_TERMINAL_EXECUTIONS) the Python bind supplies.
 * Rows without a text `id` are never dropped ("id IN (…)" cannot match NULL).
 * Returns the surviving rows serialised as a JSON array. */
char *_prune_unlocked(const json_t *rows, long max_terminal) {
    if (!rows || rows->type != JSON_ARRAY) return spc_dup("[]");

    size_t n = json_len(rows);
    size_t nterm = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *row = json_get(rows, i);
        if (row && row->type == JSON_OBJECT && spc_terminal_status(row)) nterm++;
    }

    long keep = max_terminal > 0 ? max_terminal : 0;
    size_t *pruned = NULL; /* indices dropped, by original position */
    size_t npruned = 0;

    if (nterm > 0 && (long)nterm > keep) {
        spc_term_row *rank = calloc(nterm, sizeof *rank);
        if (!rank) return NULL;
        size_t k = 0;
        for (size_t i = 0; i < n; i++) {
            json_t *row = json_get(rows, i);
            if (row && row->type == JSON_OBJECT && spc_terminal_status(row))
                spc_fill_term_row(&rank[k++], row, i);
        }
        qsort(rank, nterm, sizeof *rank, spc_term_cmp);

        pruned = malloc(nterm * sizeof *pruned);
        if (!pruned) { free(rank); return NULL; }
        for (size_t r = (size_t)keep; r < nterm; r++) {
            if (!rank[r].id_text) continue;
            pruned[npruned++] = rank[r].idx;
        }
        free(rank);
    }

    json_t *out = json_new_array();
    if (!out) { free(pruned); return NULL; }

    for (size_t i = 0; i < n; i++) {
        bool drop = false;
        const char *id = NULL;
        json_t *row = json_get(rows, i);
        if (row && row->type == JSON_OBJECT) id = json_get_str(row, "id", NULL);
        if (id) {
            for (size_t j = 0; j < npruned && !drop; j++)
                if (pruned[j] == i) drop = true;
        }
        if (drop) continue;
        json_t *copy = row ? json_copy(row) : NULL;
        if (copy) json_append(out, copy);
    }
    free(pruned);

    char *text = json_serialize(out);
    json_free(out);
    return text ? text : spc_dup("[]");
}

/* ------------------------------------------------------------------ */
/* cron/notepad.py, cron/suggestions.py, cron/delivery_queue.py paths  */
/* ------------------------------------------------------------------ */

/* PoP: _current_notepad_file @ cron/notepad.py:_current_notepad_file */
/* NOTEPAD_FILE when set, else <home>/cron/notepad.db. */
char *_current_notepad_file(const char *home, const char *override_path) {
    return spc_cron_under_home(home, override_path, "notepad.db");
}

/* PoP: _current_suggestions_file @ cron/suggestions.py:_current_suggestions_file */
/* SUGGESTIONS_FILE when set, else <home>/cron/suggestions.json. */
char *_current_suggestions_file(const char *home, const char *override_path) {
    return spc_cron_under_home(home, override_path, "suggestions.json");
}

/* PoP: _path @ cron/delivery_queue.py:_path */
/* queue_path() with no argument: DELIVERY_DB when set, else
 * <home>/cron/deliveries.db. */
char *_path(const char *home, const char *override_path) {
    return spc_cron_under_home(home, override_path, "deliveries.db");
}

/* ------------------------------------------------------------------ */
/* cron/scheduler_provider.py: _backoff_wait_seconds                   */
/* ------------------------------------------------------------------ */

/* _EMFILE_BACKOFF_MAX_SECONDS */
#define SPC_EMFILE_BACKOFF_MAX_SECONDS (15.0 * 60.0)

/* PoP: _backoff_wait_seconds @ cron/scheduler_provider.py:_backoff_wait_seconds */
/* Plain `interval` while healthy (consecutive_failures <= 0, the branch every
 * normal tick takes, so no pow there); doubles per fd-exhaustion failure,
 * capped at 15 minutes, and a non-finite product also caps. */
double _backoff_wait_seconds(double interval, int consecutive_failures) {
    if (consecutive_failures <= 0) return interval;
    double wait = interval * ldexp(1.0, consecutive_failures - 1);
    if (!isfinite(wait) || wait > SPC_EMFILE_BACKOFF_MAX_SECONDS)
        return SPC_EMFILE_BACKOFF_MAX_SECONDS;
    return wait;
}

/* ------------------------------------------------------------------ */
/* cron/scheduler_delivery.py: notify / lane / seed decisions          */
/* ------------------------------------------------------------------ */

/* PoP: cc1475_cron_delivery_notify_enabled_json @ cron/scheduler_delivery.py:_cron_delivery_notify_enabled */
/* Resolve cron.delivery.notify, default true: only an explicit JSON false
 * disables it, and a missing or malformed section keeps the default so a typo
 * cannot silently mute briefs. Returns "true"/"false" (a JSON scalar, matching
 * the Python bool). */
char *cc1475_cron_delivery_notify_enabled_json(const json_t *cfg) {
    bool enabled = true;

    if (cfg && cfg->type == JSON_OBJECT) {
        json_t *cron_cfg = json_obj_get(cfg, "cron");
        if (cron_cfg && cron_cfg->type == JSON_OBJECT) {
            json_t *delivery_cfg = json_obj_get(cron_cfg, "delivery");
            if (delivery_cfg && delivery_cfg->type == JSON_OBJECT) {
                json_t *notify = json_obj_get(delivery_cfg, "notify");
                /* `is not False`: any other node (0, "false", null) leaves it on. */
                if (notify && notify->type == JSON_BOOL && !notify->bool_val)
                    enabled = false;
            }
        }
    }

    json_t *node = json_new_bool(enabled);
    if (!node) return NULL;
    char *out = json_serialize(node);
    json_free(node);
    return out;
}

/* PoP: cc1895_delivery_lane_value_json @ cron/scheduler_delivery.py:_delivery_lane_value */
/* Raw deliver-lane value for a run outcome: job.failure_deliver when
 * for_failure and the job overrides it with something whose str().strip() is
 * non-empty, else job.deliver, else "local". Serialised so a non-string lane
 * (and the caller's bookkeeping) sees the exact node the notice routed through
 * (NS-788). */
char *cc1895_delivery_lane_value_json(const json_t *job, bool for_failure) {
    json_t *lane = NULL;

    if (job && job->type == JSON_OBJECT) {
        if (for_failure) {
            json_t *failure = json_obj_get(job, "failure_deliver");
            if (failure && failure->type != JSON_NULL) {
                bool present = true;
                if (failure->type == JSON_STRING)
                    present = !spc_blank(failure->str_val);
                if (present) lane = failure;
            }
        }
        if (!lane) {
            lane = json_obj_get(job, "deliver");
            if (!lane) {
                json_t *local = json_new_string("local");
                if (!local) return NULL;
                char *out = json_serialize(local);
                json_free(local);
                return out;
            }
        }
    } else {
        return spc_dup("null");
    }

    json_t *copy = json_copy(lane);
    if (!copy) return NULL;
    char *out = json_serialize(copy);
    json_free(copy);
    return out;
}

/* PoP: _inchannel_seed_allowed @ cron/scheduler_delivery.py:_inchannel_seed_allowed */
/* Group keys are user-isolated (…:group:<chat_id>:<user_id>), so seeding one
 * without a real user_id forges a session no reply resolves to — worse than no
 * seed. DM keys omit user_id, so DMs are always seedable. Python's bool() is
 * used on user_id as-is: a whitespace-only id is truthy there and stays so
 * here. */
bool _inchannel_seed_allowed(bool is_dm, const char *user_id) {
    if (is_dm) return true;
    return user_id && user_id[0] != '\0';
}

/* ------------------------------------------------------------------ */
/* cron/skill_blueprints.py: blueprint_to_job_spec                     */
/* ------------------------------------------------------------------ */

/* PoP: blueprint_to_job_spec @ cron/skill_blueprints.py:blueprint_to_job_spec */
/* cron.jobs.create_job kwargs for a BlueprintSpec:
 *   prompt, schedule, name, deliver, skills, model, provider,
 *   enabled_toolsets, no_agent
 * `spec` carries the dataclass fields as JSON; `name` overrides the derived
 * "blueprint:<skill_name>" (an empty name is falsy, as in Python). `skills` is
 * [skill_name] when skill_name is truthy, else null. */
char *blueprint_to_job_spec(const json_t *spec, const char *name) {
    json_t *skill_node = spec ? json_obj_get(spec, "skill_name") : NULL;

    char *derived = NULL;
    if (!name || !*name) {
        char *skill_text = spc_str_of(json_obj_get(spec, "skill_name"));
        if (skill_text) {
            derived = spc_join3("blueprint:", skill_text, "");
            free(skill_text);
        }
        if (!derived) return NULL;
    }

    json_t *out = json_new_object();
    if (!out) { free(derived); return NULL; }

    json_set(out, "prompt", spc_field(spec, "prompt"));
    json_set(out, "schedule", spc_field(spec, "schedule"));
    json_set(out, "name", json_new_string((name && *name) ? name : derived));
    json_set(out, "deliver", spc_field(spec, "deliver"));
    if (spc_truthy(skill_node)) {
        json_t *skills = json_new_array();
        if (skills) {
            json_append(skills, json_copy(skill_node));
            json_set(out, "skills", skills);
        } else {
            json_set(out, "skills", json_new_null());
        }
    } else {
        json_set(out, "skills", json_new_null());
    }
    json_set(out, "model", spc_field(spec, "model"));
    json_set(out, "provider", spc_field(spec, "provider"));
    json_set(out, "enabled_toolsets", spc_field(spec, "enabled_toolsets"));
    json_set(out, "no_agent", spc_field(spec, "no_agent"));
    free(derived);

    char *text = json_serialize(out);
    json_free(out);
    return text;
}

/* ------------------------------------------------------------------ */
/* cron/lifecycle_guard.py: per-read cap and the pre-scan budget      */
/* ------------------------------------------------------------------ */

/* _MAX_REFERENCED_SCRIPT_BYTES and the whole-walk limits. */
#define SPC_MAX_REFERENCED_SCRIPT_BYTES (1024L * 1024L)
#define SPC_MAX_LIFECYCLE_SCAN_BYTES    SPC_MAX_REFERENCED_SCRIPT_BYTES /* 1 MiB */
#define SPC_MAX_LIFECYCLE_SCAN_LINES    16384L
#define SPC_MAX_LIFECYCLE_SCAN_LINE_BYTES (64L * 1024L)

/* PoP: cc1440_capped_read_limit_json @ cron/lifecycle_guard.py:_capped_read_limit */
/* Per-read byte cap: never above the per-file cap, never negative; NULL means
 * "no caller cap" and yields the per-file cap. One definition so local and
 * remote reads cannot diverge. */
long cc1440_capped_read_limit_json(const long *max_bytes) {
    if (!max_bytes) return SPC_MAX_REFERENCED_SCRIPT_BYTES;
    if (*max_bytes <= 0) return 0;
    return *max_bytes < SPC_MAX_REFERENCED_SCRIPT_BYTES
               ? *max_bytes
               : SPC_MAX_REFERENCED_SCRIPT_BYTES;
}

/* PoP: cc1441_lifecycle_scan_root_within_budget_json @ cron/lifecycle_guard.py:lifecycle_scan_root_within_budget */
/* Whether *text* may safely enter an optional tokenizer pass — a FRESH budget,
 * independent of the full guard's walk, so the prescan may pass while the walk
 * later exhausts and still fails closed. Charged before tokenization:
 *   1. the UTF-8 byte length against the walk's byte budget (a C string's
 *      length is already the encoded length);
 *   2. the '\n' + 1 line count against the line budget;
 *   3. the longest physical line against the shlex-quadratic bound.
 * False is not a verdict (or an error): callers must still run the full guard. */
bool cc1441_lifecycle_scan_root_within_budget_json(const char *text) {
    if (!text) return false; /* Python: AttributeError, swallowed into False */

    size_t len = strlen(text);
    if ((double)len > (double)SPC_MAX_LIFECYCLE_SCAN_BYTES) return false;

    long lines = 1;
    size_t longest = 0, run = 0;
    for (const char *p = text; *p; p++) {
        if (*p == '\n') {
            lines++;
            if (run > longest) longest = run;
            run = 0;
        } else {
            run++;
        }
    }
    if (run > longest) longest = run;

    if (lines > SPC_MAX_LIFECYCLE_SCAN_LINES) return false;
    if ((double)longest > (double)SPC_MAX_LIFECYCLE_SCAN_LINE_BYTES) return false;
    return true;
}
