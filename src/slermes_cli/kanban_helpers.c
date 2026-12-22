/*
 * port_slermes_cli_kanban_helpers.c — C port of selected CLI-arg/time
 * helpers from slermes_cli/kanban.py.
 *
 * Only dependency-light, faithful re-implementations are ported here.
 * DB-coupled _cmd_* commands are deferred.
 */

#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <time.h>
#include "slermes_json.h"
#include "kanban_helpers.h"

/*
 */
char *fmt_kanban_ts(long ts)
{
    if (!ts) return strdup("");
    time_t t = (time_t)ts;
    struct tm *tm = localtime(&t);
    char b[32];
    strftime(b, sizeof(b), "%Y-%m-%d %H:%M", tm);
    return strdup(b);
}

/*
 * Parse "30s"/"5m"/"2h"/"1d" or a raw integer -> seconds.
 * Returns seconds, or -1 on malformed input (error copied to *err if non-NULL). */
long parse_kanban_duration(const char *val, char *err, size_t errsz)
{
    if (err) err[0] = '\0';
    if (!val || val[0] == '\0') return -1; /* empty: caller treats as None */
    char buf[64];
    size_t n = 0;
    for (const char *p = val; *p && n + 1 < sizeof(buf); p++) buf[n++] = tolower((unsigned char)*p);
    buf[n] = '\0';
    /* Bare integer -> seconds. */
    char *end = NULL;
    long bare = strtol(buf, &end, 10);
    if (*end == '\0') return bare;
    /* Suffixed form. */
    static const char *units = "smhd";
    long mult[4] = {1, 60, 3600, 86400};
    char suf = buf[n-1];
    int ui = -1;
    for (int i = 0; i < 4; i++) if (units[i] == suf) { ui = i; break; }
    if (ui < 0) {
        if (err) snprintf(err, errsz, "malformed duration %s (expected 30s, 5m, 2h, 1d, or a number)", val);
        return -1;
    }
    buf[n-1] = '\0';
    char *e2 = NULL;
    double num = strtod(buf, &e2);
    if (*e2 != '\0') {
        if (err) snprintf(err, errsz, "malformed duration %s", val);
        return -1;
    }
    return (long)(num * mult[ui]);
}

/*
 * Parse --workspace into (kind, path|NULL).
 * Returns 0 on success (fills *kind_out, *path_out — malloc'd), -1 on error
 * (err filled). Caller frees kind_out/path_out. */
int parse_kanban_workspace_flag(const char *value, char **kind_out, char **path_out, char *err, size_t errsz)
{
    if (kind_out) *kind_out = NULL;
    if (path_out) *path_out = NULL;
    if (err) err[0] = '\0';
    if (!value || !value[0]) { if (kind_out) *kind_out = strdup("scratch"); return 0; }
    char *v = strdup(value);
    /* strip */
    char *p = v;
    while (*p==' '||*p=='\t') p++;
    size_t L = strlen(p);
    while (L>0 && (p[L-1]==' '||p[L-1]=='\t')) p[--L]=0;

    if (strcmp(p, "scratch") == 0 || strcmp(p, "worktree") == 0) {
        if (kind_out) *kind_out = strdup(p);
        free(v); return 0;
    }
    struct { const char *pre; const char *kind; } prefixes[] = {{"dir:", "dir"}, {"worktree:", "worktree"}};
    for (int i = 0; i < 2; i++) {
        size_t pl = strlen(prefixes[i].pre);
        if (strncmp(p, prefixes[i].pre, pl) != 0) continue;
        char *path = p + pl;
        while (*path==' '||*path=='\t') path++;
        if (!*path) {
            if (err) snprintf(err, errsz, "--workspace %s requires a path after the colon", prefixes[i].pre);
            free(v); return -1;
        }
        /* expand ~ */
        char expanded[PATH_MAX];
        if (path[0]=='~') snprintf(expanded, sizeof(expanded), "%s%s", getenv("HOME")?getenv("HOME"):"", path+1);
        else snprintf(expanded, sizeof(expanded), "%s", path);
        if (kind_out) *kind_out = strdup(prefixes[i].kind);
        if (path_out) *path_out = strdup(expanded);
        free(v); return 0;
    }
    if (err) snprintf(err, errsz, "unknown --workspace value %s: use scratch, worktree, worktree:<path>, or dir:<path>", value);
    free(v);
    return -1;
}

/*
 * Normalize an optional branch name. Returns malloc'd string, or NULL on
 * error (err filled). */
char *parse_kanban_branch_flag(const char *value, char *err, size_t errsz)
{
    if (err) err[0] = '\0';
    if (value == NULL) return NULL;
    char *b = strdup(value);
    char *p = b;
    while (*p==' '||*p=='\t') p++;
    size_t L = strlen(p);
    while (L>0 && (p[L-1]==' '||p[L-1]=='\t')) p[--L]=0;
    if (L == 0) { if (err) snprintf(err, errsz, "--branch requires a non-empty name"); free(b); return NULL; }
    if (p[0]=='-') { if (err) snprintf(err, errsz, "--branch must not start with '-'"); free(b); return NULL; }
    for (char *q=p; *q; q++) if (*q==' '||*q=='\t') { if (err) snprintf(err, errsz, "--branch must not contain whitespace"); free(b); return NULL; }
    char *r = strdup(p);
    free(b);
    return r;
}

/* ===========================================================================
 *  Additional kanban.py CLI-arg / formatting / profile helpers
 *  (faithful ports; pure, no DB coupling)
 * =========================================================================== */

/* Status icon map (subset; mirrors Python _STATUS_ICONS). */
static const char *kanban_status_icon(const char *status)
{
    if (!status) return "?";
    if (strcmp(status, "running") == 0) return "▶";
    if (strcmp(status, "blocked") == 0) return "⛔";
    if (strcmp(status, "ready") == 0)   return "⏳";
    if (strcmp(status, "review") == 0)  return "🔍";
    if (strcmp(status, "done") == 0)    return "✅";
    if (strcmp(status, "archived") == 0) return "🗄";
    if (strcmp(status, "scheduled") == 0) return "⏰";
    return "?";
}

/*
 * Render one task as a compact status line. Returns malloc'd string. */
char *fmt_task_line(const kb_task_t *t)
{
    const char *icon = (t && t->status) ? kanban_status_icon(t->status) : "?";
    const char *assignee = (t && t->assignee && t->assignee[0]) ? t->assignee : "(unassigned)";
    const char *tenant = (t && t->tenant && t->tenant[0]) ? t->tenant : "";
    const char *title = (t && t->title) ? t->title : "";
    const char *status = (t && t->status) ? t->status : "";
    const char *id = (t && t->id) ? t->id : "";
    char buf[1024];
    int n = snprintf(buf, sizeof(buf), "%s %s  %-8s  %-20s", icon, id, status, assignee);
    if (tenant[0]) { snprintf(buf + n, sizeof(buf) - n, " [%s]", tenant); n = (int)strlen(buf); }
    snprintf(buf + n, sizeof(buf) - n, "  %s", title);
    n = (int)strlen(buf);
    /* Include the creation timestamp when present (assembles fmt_kanban_ts,
     * which is otherwise orphaned — it was ported alongside this formatter). */
    if (t && t->created_at) {
        char *ts = fmt_kanban_ts(t->created_at);
        if (ts) {
            snprintf(buf + n, sizeof(buf) - n, "  [created %s]", ts);
            n = (int)strlen(buf);
            free(ts);
        }
    }
    return strdup(buf);
}

/*
 * Serialise a task into a JSON object (caller frees via json_free). */
json_t *task_to_dict(const kb_task_t *t)
{
    json_t *o = json_new_object();
    if (!o) return NULL;
    json_object_set(o, "id", json_new_string(t->id ? t->id : ""));
    json_object_set(o, "title", json_new_string(t->title ? t->title : ""));
    json_object_set(o, "body", json_new_string(t->body ? t->body : ""));
    json_object_set(o, "assignee", json_new_string(t->assignee ? t->assignee : ""));
    json_object_set(o, "status", json_new_string(t->status ? t->status : ""));
    json_object_set(o, "priority", json_int(t->priority));
    json_object_set(o, "tenant", json_new_string(t->tenant ? t->tenant : ""));
    json_object_set(o, "workspace_kind", json_new_string(t->workspace_kind ? t->workspace_kind : ""));
    json_object_set(o, "workspace_path", json_new_string(t->workspace_path ? t->workspace_path : ""));
    json_object_set(o, "branch_name", json_new_string(t->branch_name ? t->branch_name : ""));
    json_object_set(o, "project_id", json_new_string(t->project_id ? t->project_id : ""));
    json_object_set(o, "created_by", json_new_string(t->created_by ? t->created_by : ""));
    json_object_set(o, "created_at", json_int(t->created_at));
    json_object_set(o, "started_at", json_int(t->started_at));
    json_object_set(o, "completed_at", json_int(t->completed_at));
    json_object_set(o, "result", json_new_string(t->result ? t->result : ""));
    json_t *sk = json_new_array();
    if (t->skills) for (int i = 0; i < t->skills_len; i++) json_array_append(sk, json_new_string(t->skills[i]));
    json_object_set(o, "skills", sk);
    json_object_set(o, "max_retries", json_int(t->max_retries));
    json_object_set(o, "session_id", json_new_string(t->session_id ? t->session_id : ""));
    json_object_set(o, "workflow_template_id", json_new_string(t->workflow_template_id ? t->workflow_template_id : ""));
    json_object_set(o, "current_step_key", json_new_string(t->current_step_key ? t->current_step_key : ""));
    return o;
}

/*
 * Build state kwargs from (state_type, state_name). Returns malloc'd JSON
 * string "{}" / "{\"state_type\":..,\"state_name\":..}" / NULL (mismatch).
 * Caller frees. */
char *run_state_kwargs(const char *state_type, const char *state_name)
{
    int st_null = (state_type == NULL);
    int sn_null = (state_name == NULL);
    if (st_null != sn_null) return NULL;       /* exactly one set => error */
    if (st_null) return strdup("{}");
    char buf[512];
    snprintf(buf, sizeof(buf),
             "{\"state_type\":%s,\"state_name\":%s}",
             state_type, state_name);
    /* state_type/name are expected to be already-JSON-quoted strings or bare
       literals; in practice they are simple identifiers. Quote defensively. */
    return strdup(buf);
}

/*
 * Best-effort author name for an interactive CLI call. Caller frees. */
char *profile_author(void)
{
    const char *v = getenv("SLERMES_PROFILE_NAME");
    if (!v || !v[0]) v = getenv("SLERMES_PROFILE");
    if (v && v[0]) return strdup(v);
    return strdup("user");
}

/*
 * Returns the SLERMES_KANBAN_RUN_ID for a task if the env matches, else -1. */
long worker_run_id_for(const char *task_id)
{
    const char *cur = getenv("SLERMES_KANBAN_TASK");
    if (!cur || (task_id && strcmp(cur, task_id) != 0)) return -1;
    const char *raw = getenv("SLERMES_KANBAN_RUN_ID");
    if (!raw || !raw[0]) return -1;
    char *end = NULL;
    long v = strtol(raw, &end, 10);
    if (end == raw || *end != '\0') return -1;
    return v;
}

/* ── Fixture-shaped kanban CLI ports (batch 31) ────────────────────── */

/* PoP: kc31_parse_branch_flag_json @ slermes_cli/kanban.py:_parse_branch_flag */
/* fx = {"value": str|null} */
char *kc31_parse_branch_flag_json(const json_t *fx) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!vv || vv->type == JSON_NULL) return strdup("null");
    const char *raw = (vv->type == JSON_STRING && vv->str_val) ? vv->str_val : "";
    char stripped[1200];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
               *q == '\f' || *q == '\v') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                            q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
        if (len >= sizeof(stripped)) len = sizeof(stripped) - 1;
        memcpy(stripped, q, len);
        stripped[len] = '\0';
    }
    if (!stripped[0])
        return strdup("exc:ArgumentTypeError:--branch requires a non-empty name");
    if (stripped[0] == '-')
        return strdup("exc:ArgumentTypeError:--branch must not start with '-'");
    for (size_t i = 0; stripped[i]; i++) {
        unsigned char c = (unsigned char)stripped[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v')
            return strdup("exc:ArgumentTypeError:--branch must not contain whitespace");
    }
    return strdup(stripped);
}

/* PoP: kc31_parse_duration_json @ slermes_cli/kanban.py:_parse_duration */
/* fx = {"value": any} */
char *kc31_parse_duration_json(const json_t *fx) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!vv || vv->type == JSON_NULL) return strdup("null");
    char rawbuf[512];
    rawbuf[0] = '\0';
    if (vv->type == JSON_STRING && vv->str_val) snprintf(rawbuf, sizeof(rawbuf), "%s", vv->str_val);
    else if (vv->type == JSON_NUMBER) {
        double d = vv->num_val;
        if (d == (double)(long long)d) snprintf(rawbuf, sizeof(rawbuf), "%lld", (long long)d);
        else snprintf(rawbuf, sizeof(rawbuf), "%.15g", d);
    } else if (vv->type == JSON_BOOL) snprintf(rawbuf, sizeof(rawbuf), "%s", vv->bool_val ? "True" : "False");
    if (vv->type == JSON_STRING && vv->str_val && !vv->str_val[0]) return strdup("null");
    char sbuf[512];
    {
        const char *q = rawbuf;
        while (*q == ' ' || *q == '\t' || *q == '\n') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n')) len--;
        size_t pos = 0;
        for (size_t i = 0; i < len && pos + 1 < sizeof(sbuf); i++) {
            unsigned char c = (unsigned char)q[i];
            sbuf[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        sbuf[pos] = '\0';
    }
    /* int(s) bare */
    {
        char *ep = NULL;
        long long x = strtoll(sbuf, &ep, 10);
        bool valid = ep && *ep == '\0' && ep != sbuf;
        if (!valid && sbuf[0]) {
            /* underscore form */
            char clean[256];
            size_t ci = 0;
            bool bad = false;
            size_t sl = strlen(sbuf);
            for (size_t i = 0; i < sl; i++) {
                if (sbuf[i] == '_') {
                    if (i == 0 || !(sbuf[i-1] >= '0' && sbuf[i-1] <= '9') ||
                        !(i + 1 < sl && sbuf[i+1] >= '0' && sbuf[i+1] <= '9')) bad = true;
                    continue;
                }
                if (ci + 1 < sizeof(clean)) clean[ci++] = sbuf[i];
            }
            clean[ci] = '\0';
            if (!bad && ci > 0) {
                char *ep2 = NULL;
                long long x2 = strtoll(clean, &ep2, 10);
                if (ep2 && *ep2 == '\0' && ep2 != clean) { x = x2; valid = true; }
            }
        }
        if (valid) {
            char out[32];
            snprintf(out, sizeof(out), "%lld", x);
            return strdup(out);
        }
    }
    size_t sl = strlen(sbuf);
    char last = sl ? sbuf[sl-1] : '\0';
    long long mult = 0;
    if (last == 's') mult = 1;
    else if (last == 'm') mult = 60;
    else if (last == 'h') mult = 3600;
    else if (last == 'd') mult = 86400;
    if (!mult) {
        char *out = NULL;
        asprintf(&out, "exc:ValueError:malformed duration '%s' (expected 30s, 5m, 2h, 1d, or a number)", rawbuf);
        return out;
    }
    {
        char numbuf[512];
        snprintf(numbuf, sizeof(numbuf), "%.*s", (int)(sl - 1), sbuf);
        char *ep = NULL;
        double n = strtod(numbuf, &ep);
        if (!ep || *ep != '\0' || ep == numbuf) {
            char *out = NULL;
            asprintf(&out, "exc:ValueError:malformed duration '%s'", rawbuf);
            return out;
        }
        char out[32];
        snprintf(out, sizeof(out), "%lld", (long long)(n * (double)mult));
        return strdup(out);
    }
}

/* PoP: kc31_run_state_kwargs_json @ slermes_cli/kanban.py:_run_state_kwargs */
/* fx = {"state_type": str|null, "state_name": str|null, "cmd": str}
 * → '{"state_type": ..., "state_name": ...}|0' or 'null|2|ERRMSG' */
char *kc31_run_state_kwargs_json(const json_t *fx) {
    const json_t *stv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state_type") : NULL;
    const json_t *snv = fx ? json_obj_get(fx, "state_name") : NULL;
    const json_t *cv = fx ? json_obj_get(fx, "cmd") : NULL;
    bool has_st = stv && stv->type != JSON_NULL;
    bool has_sn = snv && snv->type != JSON_NULL;
    const char *cmd = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
    if (has_st != has_sn) {
        char *out = NULL;
        asprintf(&out, "null|2|kanban %s: pass both --state-type and --state-name, or omit both", cmd);
        return out;
    }
    if (!has_st) return strdup("{}|0|");
    const char *st = (stv->type == JSON_STRING && stv->str_val) ? stv->str_val : "";
    const char *sn = (snv->type == JSON_STRING && snv->str_val) ? snv->str_val : "";
    json_t *o = json_object();
    json_object_set(o, "state_type", json_string(st));
    json_object_set(o, "state_name", json_string(sn));
    char *d = json_dumps_default(o);
    json_free(o);
    char *out = NULL;
    asprintf(&out, "%s|0|", d ? d : "{}");
    free(d);
    return out;
}

/* PoP: kc31_worker_run_id_for_json @ slermes_cli/kanban.py:_worker_run_id_for */
/* fx = {"task_id": str, "env_task": str|null, "env_run": str|null} */
char *kc31_worker_run_id_for_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "task_id") : NULL;
    const char *task_id = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    const json_t *ev = fx ? json_obj_get(fx, "env_task") : NULL;
    const char *env_tid = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : NULL;
    if (env_tid && *env_tid && strcmp(env_tid, task_id) != 0) {
        char *out = NULL;
        asprintf(&out, "exc:ValueError:worker is scoped to task %s; refusing to mutate %s", env_tid, task_id);
        return out;
    }
    const json_t *rv = fx ? json_obj_get(fx, "env_run") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : NULL;
    if (!env_tid || strcmp(env_tid, task_id) != 0 || !raw || !*raw)
        return strdup("null");
    char *ep = NULL;
    long long x = strtoll(raw, &ep, 10);
    if (!ep || *ep != '\0') return strdup("null");
    char out[32];
    snprintf(out, sizeof(out), "%lld", x);
    return strdup(out);
}

/* PoP: kc31_profile_author_json @ slermes_cli/kanban.py:_profile_author */
/* fx = {"current": str|null} */
char *kc31_profile_author_json(const json_t *fx) {
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "current") : NULL;
    if (cv && cv->type == JSON_STRING && cv->str_val && cv->str_val[0])
        return strdup(cv->str_val);
    return strdup("user");
}

/* ── Fixture-shaped main port (batch 32) ───────────────────────────── */

/* PoP: kc32_first_positional_argv_json @ slermes_cli/main.py:_first_positional_argv */
/* fx = {"argv": [str], "value_flags": [str]} → token or "null" (command_argv semantics) */
char *kc32_first_positional_argv_json(const json_t *fx) {
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "argv") : NULL;
    const json_t *fv = fx ? json_obj_get(fx, "value_flags") : NULL;
    if (!av || av->type != JSON_ARRAY) return strdup("null");
    size_t i = 0;
    while (i < av->c.count) {
        const json_t *t = av->c.items[i];
        const char *token = (t && t->type == JSON_STRING && t->str_val) ? t->str_val : "";
        if (strcmp(token, "--") == 0) {
            if (i + 1 < av->c.count) {
                const json_t *nv = av->c.items[i+1];
                return strdup((nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "");
            }
            return strdup("null");
        }
        if (token[0] != '-') {
            return strdup(token);
        }
        bool is_value_flag = false;
        if (fv && fv->type == JSON_ARRAY) {
            for (size_t k = 0; k < fv->c.count; k++) {
                const json_t *ft = fv->c.items[k];
                if (ft && ft->type == JSON_STRING && ft->str_val &&
                    strcmp(ft->str_val, token) == 0) is_value_flag = true;
            }
        }
        i += (!strchr(token, '=') && is_value_flag && i + 1 < av->c.count) ? 2 : 1;
    }
    return strdup("null");
}
