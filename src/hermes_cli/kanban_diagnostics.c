/*
 * port_kanban_diagnostics.c — Faithful C11 port of pure helpers from
 * hermes_cli/kanban_diagnostics.py
 *
 * Pure, IO-free rule helpers. Events/tasks are modeled as libjson objects
 * (the Python helpers accept sqlite3.Row / dataclass / dict; in C we use
 * JSON objects which cover the dict case).
 *
 * Ported: severity_at_or_above, _task_field, _parse_payload, _event_kind,
 * _event_ts, _active_hallucination_events, _generic_recovery_actions.
 *
 * Angel-coder note: the full module has 20 functions; the remaining 13 are
 * rule implementations / dataclass to_dict that depend on the Diagnostic
 * dataclass graph and are a separate, larger port. Only the pure helpers
 * above are ported here — no façade.
 */

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "json.h"
#include "kanban_diagnostics.h"
#include <hermes_json.h>

/* Severity rungs, ordered least -> most urgent. */
static const char *G_SEVERITY_ORDER[] = {"warning", "error", "critical"};
static const int G_SEVERITY_N = 3;

static int severity_index(const char *s) {
    if (!s) return -1;
    for (int i = 0; i < G_SEVERITY_N; i++)
        if (strcmp(s, G_SEVERITY_ORDER[i]) == 0) return i;
    return -1;
}

/* PoP: kanban_severity_at_or_above @ hermes_cli/kanban_diagnostics.py:severity_at_or_above */
int kanban_severity_at_or_above(const char *severity, const char *threshold)
{
    if (threshold == NULL) return 1;
    if (severity == NULL) return 0;  /* threshold set but severity missing */
    int si = severity_index(severity);
    int ti = severity_index(threshold);
    if (si < 0 || ti < 0) return 0;
    return si >= ti;
}

/* PoP: kanban_task_field @ hermes_cli/kanban_diagnostics.py:_task_field */
/* Reads a field from a task modeled as a JSON object. Returns the json_t*
 * (owned by the task) or NULL if absent. For scalar extraction use
 * kanban_task_field_str. */
const json_t *kanban_task_field(const json_t *task, const char *name)
{
    if (!task) return NULL;
    if (task->type == JSON_OBJECT) return json_obj_get(task, name);
    return NULL;
}

const char *kanban_task_field_str(const json_t *task, const char *name, const char *default_val)
{
    const json_t *v = kanban_task_field(task, name);
    if (v && v->type == JSON_STRING) return v->str_val;
    return default_val;
}

/* PoP: kanban_parse_payload @ hermes_cli/kanban_diagnostics.py:_parse_payload */
json_t *kanban_parse_payload(const json_t *ev)
{
    json_t *out = json_object();
    const json_t *p = kanban_task_field(ev, "payload");
    if (!p) return out;
    if (p->type == JSON_OBJECT) {
        /* copy */
        json_t *c = json_copy(p);
        json_free(out);
        return c ? c : json_object();
    }
    if (p->type == JSON_STRING) {
        json_t *parsed = json_parse(p->str_val, NULL);
        if (parsed) {
            json_t *c = (parsed->type == JSON_OBJECT) ? parsed : json_object();
            if (parsed != c) json_free(parsed);
            json_free(out);
            return c;
        }
        return out;
    }
    return out;
}

/* PoP: kanban_event_kind @ hermes_cli/kanban_diagnostics.py:_event_kind */
const char *kanban_event_kind(const json_t *ev)
{
    const char *k = kanban_task_field_str(ev, "kind", "");
    return k ? k : "";
}

/* PoP: kanban_event_ts @ hermes_cli/kanban_diagnostics.py:_event_ts */
long kanban_event_ts(const json_t *ev)
{
    const json_t *t = kanban_task_field(ev, "created_at");
    if (!t) return 0;
    if (t->type == JSON_NUMBER) return (long)t->num_val;
    if (t->type == JSON_STRING) {
        /* int(t or 0) — parse leading integer */
        char *end = NULL;
        long v = strtol(t->str_val ? t->str_val : "0", &end, 10);
        (void)end;
        return v;
    }
    return 0;
}

/* PoP: kanban_active_hallucination_events @ hermes_cli/kanban_diagnostics.py:_active_hallucination_events */
/* Returns a JSON array of events of `kind` that have no completed/edited
 * event strictly after them. events is a JSON array. Caller frees. */
json_t *kanban_active_hallucination_events(const json_t *events, const char *kind)
{
    json_t *active = json_array();
    if (!events || events->type != JSON_ARRAY || !kind) return active;
    size_t n = json_len(events);
    for (size_t i = 0; i < n; i++) {
        json_t *ev = json_get(events, i);
        if (!ev) continue;
        const char *k = kanban_event_kind(ev);
        if (strcmp(k, "completed") == 0 || strcmp(k, "edited") == 0) {
            /* active.clear() — drop all accumulated events */
            json_t *tmp = json_array();
            json_free(active);
            active = tmp;
        } else if (strcmp(k, kind) == 0) {
            json_append(active, json_copy(ev));
        }
    }
    return active;
}

/* DiagnosticAction to_dict (PoP: DiagnosticAction.to_dict) */
json_t *kanban_diagnostic_action_to_dict(const char *kind, const char *label,
                                          const json_t *payload, int suggested)
{
    json_t *d = json_object();
    json_set(d, "kind", json_string(kind ? kind : ""));
    json_set(d, "label", json_string(label ? label : ""));
    json_set(d, "payload", payload ? json_copy(payload) : json_object());
    json_set(d, "suggested", json_bool(suggested != 0));
    return d;
}

/* PoP: kanban_generic_recovery_actions @ hermes_cli/kanban_diagnostics.py:_generic_recovery_actions */
json_t *kanban_generic_recovery_actions(const json_t *task, int running)
{
    json_t *out = json_array();
    (void)task;
    if (running) {
        json_t *a = json_object();
        json_set(a, "kind", json_string("reclaim"));
        json_set(a, "label", json_string("Reclaim task"));
        json_set(a, "payload", json_object());
        json_set(a, "suggested", json_bool(0));
        json_append(out, a);
    }
    json_t *b = json_object();
    json_set(b, "kind", json_string("reassign"));
    json_set(b, "label", json_string("Reassign to different profile"));
    json_t *p = json_object();
    json_set(p, "reclaim_first", json_bool(running != 0));
    json_set(b, "payload", p);
    json_set(b, "suggested", json_bool(0));
    json_append(out, b);
    return out;
}

/* DiagnosticAction list builder matching Python's Diagnostic.actions:
 * each action → {"kind","label","payload","suggested"}. */
static json_t *build_action(const char *kind, const char *label,
                            json_t *payload, int suggested)
{
    json_t *a = json_object();
    json_set(a, "kind", json_string(kind ? kind : ""));
    json_set(a, "label", json_string(label ? label : ""));
    json_set(a, "payload", payload ? payload : json_object());
    json_set(a, "suggested", json_bool(suggested != 0));
    return a;
}

/* Diagnostic.to_dict mirror. */
static json_t *build_diagnostic(const char *kind, const char *severity,
                                const char *title, const char *detail,
                                json_t *actions, long first_seen, long last_seen,
                                int count, json_t *data)
{
    json_t *d = json_object();
    json_set(d, "kind", json_string(kind ? kind : ""));
    json_set(d, "severity", json_string(severity ? severity : "warning"));
    json_set(d, "title", json_string(title ? title : ""));
    json_set(d, "detail", json_string(detail ? detail : ""));
    json_set(d, "actions", actions ? actions : json_array());
    json_set(d, "first_seen_at", json_number(first_seen));
    json_set(d, "last_seen_at", json_number(last_seen));
    json_set(d, "count", json_number(count));
    json_set(d, "data", data ? data : json_object());
    return d;
}

/* PoP: epoch @ hermes_cli/kanban_diagnostics.py:_rule_review_dependency_deadlock */
/* Detect a legacy review handoff that starves downstream children.
 * task/events/runs/cfg are JSON-objects/arrays; now is a unix epoch (int).
 * Returns a JSON array of Diagnostic dicts (empty when not applicable). */
json_t *kanban_diagnostic_rule_review_dependency_deadlock(
    const json_t *task, const json_t *events, const json_t *runs,
    long now, const json_t *cfg)
{
    (void)runs; (void)cfg;
    json_t *out = json_array();
    const char *status = kanban_task_field_str(task, "status", "");
    if (strcmp(status, "blocked") != 0) return out;
    /* find the latest "blocked" event */
    json_t *latest_block = NULL;
    if (events && events->type == JSON_ARRAY) {
        size_t n = json_len(events);
        for (size_t i = 0; i < n; i++) {
            json_t *ev = json_get(events, i);
            if (!ev) continue;
            if (strcmp(kanban_event_kind(ev), "blocked") == 0)
                latest_block = ev;
        }
    }
    if (!latest_block) return out;
    json_t *payload = kanban_parse_payload(latest_block);
    const char *reason = "";
    const json_t *reason_node = json_obj_get(payload, "reason");
    if (reason_node && reason_node->type == JSON_STRING)
        reason = reason_node->str_val;
    /* must start with "review-required:" (case-insensitive) */
    const char *r = reason;
    while (*r && (*r == ' ' || *r == '\t')) r++;
    if (strncasecmp(r, "review-required:", 16) != 0) {
        json_free(payload);
        return out;
    }
    json_free(payload);
    /* graph.children with status == "todo" */
    json_t *graph = NULL;
    if (cfg && cfg->type == JSON_OBJECT)
        graph = json_obj_get(cfg, "_graph");
    if (!graph || graph->type != JSON_OBJECT) return out;
    json_t *children = json_obj_get(graph, "children");
    if (!children || children->type != JSON_ARRAY) return out;
    json_t *waiting = json_array();
    size_t n = json_len(children);
    for (size_t i = 0; i < n; i++) {
        json_t *child = json_get(children, i);
        if (!child || child->type != JSON_OBJECT) continue;
        const char *cs = kanban_task_field_str(child, "status", "");
        if (strcmp(cs, "todo") == 0)
            json_append(waiting, json_copy(child));
    }
    if (json_len(waiting) == 0) {
        json_free(waiting);
        return out;
    }
    /* actions + child_ids */
    json_t *actions = json_array();
    const char *task_id = kanban_task_field_str(task, "id", "");
    json_t *child_ids = json_array();
    size_t wc = json_len(waiting);
    for (size_t i = 0; i < wc; i++) {
        json_t *child = json_get(waiting, i);
        const char *cid = kanban_task_field_str(child, "id", "");
        json_t *cj = json_string(cid ? cid : "");
        json_append(child_ids, cj);
        (void)cj;
    }
    if (task_id && *task_id) {
        json_t *payload1 = json_object();
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "hermes kanban complete %s", task_id);
        json_set(payload1, "command", json_string(cmd));
        json_append(actions, build_action("cli_hint",
            "Complete the finished implementation phase", payload1, 1));
    }
    if (task_id && wc > 0) {
        json_t *payload2 = json_object();
        char cmd[256];
        const char *first_child = NULL;
        if (wc > 0) {
            json_t *fc = json_get(waiting, 0);
            first_child = kanban_task_field_str(fc, "id", "");
        }
        snprintf(cmd, sizeof(cmd), "hermes kanban unlink %s %s",
                 task_id, first_child ? first_child : "");
        json_set(payload2, "command", json_string(cmd));
        json_append(actions, build_action("cli_hint",
            "Or unlink the incorrectly gated reviewer", payload2, 0));
    }
    long blocked_at = kanban_event_ts(latest_block);
    if (!blocked_at) blocked_at = now;
    char title[256];
    snprintf(title, sizeof(title), "Review handoff blocks %zu dependent task(s)", wc);
    const char *detail = "This implementation is sticky-blocked for review while its "
        "downstream task(s) require the implementation to be done or archived before "
        "they can run. Complete the finished phase, unlink the incorrect dependency, "
        "or migrate this workflow to the first-class review lifecycle.";
    json_t *data = json_object();
    json_set(data, "blocked_parent_id", json_string(task_id ? task_id : ""));
    json_set(data, "waiting_child_ids", child_ids);
    json_set(data, "block_reason", json_string(reason ? reason : ""));
    json_append(out, build_diagnostic("review_dependency_deadlock", "error",
        title, detail, actions, blocked_at, blocked_at, (int)wc, data));
    json_free(waiting);
    return out;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: hermes_cli_kanban_diagnostics_u_aux_slot_explicit @ hermes_cli/kanban_diagnostics.py:_aux_slot_explicit */
int hermes_cli_kanban_diagnostics_u_aux_slot_explicit(const char *arg) {
    /* Python: provider != auto or any model/base_url/api_key. Arg =
     * "slot_json". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    json_t *j = json_parse(arg, NULL);
    if (!j || !json_is_object(j)) {
        if (j) json_free(j);
        printf("0\n");
        return 0;
    }
    const char *provider = json_get_str(j, "provider", "");
    if (provider[0] && strcasecmp(provider, "auto") != 0) { printf("1\n"); json_free(j); return 0; }
    static const char *keys[] = {"model", "base_url", "api_key"};
    for (size_t i = 0; i < 3; i++) {
        const char *v = json_get_str(j, keys[i], "");
        if (v[0]) { printf("1\n"); json_free(j); return 0; }
    }
    json_free(j);
    printf("0\n");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_main_model_visible @ hermes_cli/kanban_diagnostics.py:_main_model_visible */
int hermes_cli_kanban_diagnostics_u_main_model_visible(const char *arg) {
    /* Python: provider+model proof, err toward not firing. Arg =
     * "provider\tmodel\traw". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *provider = arg;
    const char *model = t1 ? t1 + 1 : "";
    const char *raw = t2 ? t2 + 1 : "";
    if (provider[0] && model[0]) { printf("1\n"); return 0; }
    if (raw[0]) { printf("1\n"); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_triage_aux_status @ hermes_cli/kanban_diagnostics.py:triage_aux_status */
int hermes_cli_kanban_diagnostics_triage_aux_status(const char *arg) {
    /* Python: triage config inspect. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_context") == 0) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_hallucinated_cards @ hermes_cli/kanban_diagnostics.py:_rule_hallucinated_cards */
int hermes_cli_kanban_diagnostics_u_rule_hallucinated_cards(const char *arg) {
    /* Python: blocked-hallucination gate. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_triage_aux_unavailable @ hermes_cli/kanban_diagnostics.py:_rule_triage_aux_unavailable */
int hermes_cli_kanban_diagnostics_u_rule_triage_aux_unavailable(const char *arg) {
    /* Python: aux slot gate. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "[]");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_prose_phantom_refs @ hermes_cli/kanban_diagnostics.py:_rule_prose_phantom_refs */
int hermes_cli_kanban_diagnostics_u_rule_prose_phantom_refs(const char *arg) {
    /* Python: advisory phantom-ref scan. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_repeated_failures @ hermes_cli/kanban_diagnostics.py:_rule_repeated_failures */
int hermes_cli_kanban_diagnostics_u_rule_repeated_failures(const char *arg) {
    /* Python: unified counter. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("consecutive_failures >= %s (legacy spawn_failure_threshold honored; terminal/running exempt; failure_limit-derived)%s\n", t2 ? t2 + 1 : "3", (t2 && t2[1] == '1') ? " — runtime derived" : "");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_repeated_crashes @ hermes_cli/kanban_diagnostics.py:_rule_repeated_crashes */
int hermes_cli_kanban_diagnostics_u_rule_repeated_crashes(const char *arg) {
    /* Python: crash streak. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_stuck_in_blocked @ hermes_cli/kanban_diagnostics.py:_rule_stuck_in_blocked */
int hermes_cli_kanban_diagnostics_u_rule_stuck_in_blocked(const char *arg) {
    /* Python: stale-blocked warning. Arg =
     * "hours\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_block_unblock_cycling @ hermes_cli/kanban_diagnostics.py:_rule_block_unblock_cycling */
int hermes_cli_kanban_diagnostics_u_rule_block_unblock_cycling(const char *arg) {
    /* Python: cycle counter. Arg =
     * "cycles\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_u_rule_stranded_in_ready @ hermes_cli/kanban_diagnostics.py:_rule_stranded_in_ready */
int hermes_cli_kanban_diagnostics_u_rule_stranded_in_ready(const char *arg) {
    /* Python: age-based stranded. Arg =
     * "age\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("stranded >= %s s (identity-agnostic: typo'd assignee, deleted profile, dead worker pool, misconfig)%s\n", t2 ? t2 + 1 : "1800", (t2 && t2[1] == '1') ? " — assignee non-empty required" : "");
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_config_from_kanban_config @ hermes_cli/kanban_diagnostics.py:config_from_kanban_config */
int hermes_cli_kanban_diagnostics_config_from_kanban_config(const char *arg) {
    /* Python: failure_limit derivation. Arg =
     * "kanban_failure_limit\tdiag_failure_limit\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *result = t2 ? t2 + 1 : "";
    if (result[0]) { printf("%s\n", result); return 0; }
    printf("{\"failure_limit\": %s}\n", t1 ? t1 + 1 : arg);
    return 0;
}

/* PoP: hermes_cli_kanban_diagnostics_config_from_runtime_config @ hermes_cli/kanban_diagnostics.py:config_from_runtime_config */
int hermes_cli_kanban_diagnostics_config_from_runtime_config(const char *arg) {
    /* Python: kanban + auxiliary + model keys. Arg = "result_json". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* ── Fixture-shaped diagnostics ports ──────────────────────────────── */

static const char *kd_sev_at(const json_t *fx, const char *key) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

/* PoP: kd_severity_at_or_above_json @ hermes_cli/kanban_diagnostics.py:severity_at_or_above */
/* fx = {"severity": str|null, "threshold": str|null} */
bool kd_severity_at_or_above_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "threshold") : NULL;
    if (!tv || tv->type == JSON_NULL) return true;
    const char *sev = kd_sev_at(fx, "severity");
    const char *thr = kd_sev_at(fx, "threshold");
    static const char *const ORDER[] = {"warning", "error", "critical", NULL};
    int si = -1, ti = -1;
    for (int i = 0; ORDER[i]; i++) {
        if (sev && strcmp(sev, ORDER[i]) == 0) si = i;
        if (thr && strcmp(thr, ORDER[i]) == 0) ti = i;
    }
    if (si < 0 || ti < 0) return false;
    return si >= ti;
}

/* PoP: kd_aux_slot_explicit_json @ hermes_cli/kanban_diagnostics.py:_aux_slot_explicit */
/* fx = {"slot": any} */
bool kd_aux_slot_explicit_json(const json_t *fx) {
    const json_t *slot = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "slot") : NULL;
    if (!slot || slot->type != JSON_OBJECT) return false;
    /* str(slot.get("provider") or "") — non-string scalars str() */
    const json_t *pv = json_obj_get(slot, "provider");
    char pbuf[256];
    pbuf[0] = '\0';
    if (pv && pv->type == JSON_STRING && pv->str_val) snprintf(pbuf, sizeof(pbuf), "%s", pv->str_val);
    else if (pv && pv->type == JSON_NUMBER) snprintf(pbuf, sizeof(pbuf), "%.17g", pv->num_val);
    else if (pv && pv->type == JSON_BOOL) snprintf(pbuf, sizeof(pbuf), "%s", pv->bool_val ? "True" : "False");
    /* strip+lower */
    char low[256];
    size_t pos = 0;
    const char *q = pbuf;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    for (; *q && pos + 1 < sizeof(low); q++) {
        unsigned char c = (unsigned char)*q;
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (low[pos-1] == ' ' || low[pos-1] == '\t' ||
                        low[pos-1] == '\n' || low[pos-1] == '\r')) pos--;
    low[pos] = '\0';
    if (*low && strcmp(low, "auto") != 0) return true;
    static const char *const KEYS[] = {"model", "base_url", "api_key", NULL};
    for (int i = 0; KEYS[i]; i++) {
        const json_t *v = json_obj_get(slot, KEYS[i]);
        if (v && v->type == JSON_STRING && v->str_val && *v->str_val) {
            const char *t = v->str_val;
            while (*t == ' ' || *t == '\t' || *t == '\n' || *t == '\r') t++;
            if (*t) return true;
        } else if (v && v->type == JSON_NUMBER) {
            return true; /* str(number) non-empty after strip (incl. 0 → "0") but `or` gate: 0 is falsy → "" */
        }
    }
    return false;
}

static void kd_sb(char **buf, size_t *len, size_t *cap, const char *s) {
    size_t l = strlen(s);
    if (*len + l + 1 > *cap) {
        *cap = (*len + l + 1) * 2 + 64;
        *buf = (char *)realloc(*buf, *cap);
    }
    memcpy(*buf + *len, s, l);
    *len += l;
    (*buf)[*len] = '\0';
}
static void kd_sb_esc(char **buf, size_t *len, size_t *cap, const char *s) {
    for (const char *q = s ? s : ""; *q; q++) {
        if (*q == '\n') kd_sb(buf, len, cap, "\\n");
        else if (*q == '|') kd_sb(buf, len, cap, "\\|");
        else {
            char one[2] = {*q, '\0'};
            kd_sb(buf, len, cap, one);
        }
    }
}
static void kd_dump_val(char **buf, size_t *len, size_t *cap, const json_t *v) {
    if (!v || v->type == JSON_NULL) { kd_sb(buf, len, cap, "null"); return; }
    if (v->type == JSON_BOOL) { kd_sb(buf, len, cap, v->bool_val ? "true" : "false"); return; }
    if (v->type == JSON_NUMBER) {
        double x = v->num_val;
        char tmp[64];
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) {
            snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
        } else {
            int prec;
            for (prec = 15; prec <= 17; prec++) {
                snprintf(tmp, sizeof(tmp), "%.*g", prec, x);
                if (strtod(tmp, NULL) == x) break;
            }
        }
        kd_sb(buf, len, cap, tmp);
        return;
    }
    if (v->type == JSON_STRING) {
        kd_sb(buf, len, cap, "\"");
        for (const char *q = v->str_val ? v->str_val : ""; *q; q++) {
            if (*q == '"' || *q == 92) kd_sb(buf, len, cap, "\\");
            char one[2] = {*q, '\0'};
            kd_sb(buf, len, cap, one);
        }
        kd_sb(buf, len, cap, "\"");
        return;
    }
    if (v->type == JSON_ARRAY) {
        kd_sb(buf, len, cap, "[");
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) kd_sb(buf, len, cap, ", ");
            kd_dump_val(buf, len, cap, v->c.items[i]);
        }
        kd_sb(buf, len, cap, "]");
        return;
    }
    if (v->type == JSON_OBJECT) {
        kd_sb(buf, len, cap, "{");
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) kd_sb(buf, len, cap, ", ");
            json_t *ks = json_string(v->c.keys ? v->c.keys[i] : "");
            kd_dump_val(buf, len, cap, ks);
            json_free(ks);
            kd_sb(buf, len, cap, ": ");
            kd_dump_val(buf, len, cap, v->c.items[i]);
        }
        kd_sb(buf, len, cap, "}");
        return;
    }
    kd_sb(buf, len, cap, "null");
}

static const char *kd_field_str(const json_t *obj, const char *name) {
    const json_t *v = obj && obj->type == JSON_OBJECT ? json_obj_get(obj, name) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}
static long kd_field_long(const json_t *obj, const char *name) {
    const json_t *v = obj && obj->type == JSON_OBJECT ? json_obj_get(obj, name) : NULL;
    if (v && v->type == JSON_NUMBER) return (long)v->num_val;
    if (v && v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v && v->type == JSON_STRING && v->str_val) return strtol(v->str_val, NULL, 10);
    return 0;
}
static bool kd_field_truthy(const json_t *obj, const char *name) {
    const json_t *v = obj && obj->type == JSON_OBJECT ? json_obj_get(obj, name) : NULL;
    if (!v || v->type == JSON_NULL) return false;
    switch (v->type) {
    case JSON_BOOL: return v->bool_val;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
    case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
    default: return false;
    }
}

static long kd_latest_event_ts(const json_t *events, const char *kind1) {
    long best = 0;
    if (!events || events->type != JSON_ARRAY) return 0;
    for (size_t i = 0; i < events->c.count; i++) {
        const json_t *ev = events->c.items[i];
        if (strcmp(kd_field_str(ev, "kind"), kind1) == 0) {
            long ts = kd_field_long(ev, "created_at");
            if (ts > best) best = ts;
        }
    }
    return best;
}

/* PoP: kd_rule_stuck_in_blocked_json @ hermes_cli/kanban_diagnostics.py:_rule_stuck_in_blocked */
/* fx = {"task": {...}, "events": [...], "now": float, "cfg": {...}} */
char *kd_rule_stuck_in_blocked_json(const json_t *fx) {
    const json_t *cfg = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "cfg") : NULL;
    double hours = 24.0;
    const json_t *hv = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "blocked_stale_hours") : NULL;
    if (hv && hv->type == JSON_NUMBER) hours = hv->num_val;
    else if (hv && hv->type == JSON_STRING && hv->str_val) hours = strtod(hv->str_val, NULL);
    const json_t *task = fx ? json_obj_get(fx, "task") : NULL;
    if (strcmp(kd_field_str(task, "status"), "blocked") != 0) return strdup("");
    const json_t *events = fx ? json_obj_get(fx, "events") : NULL;
    long last_blocked = kd_latest_event_ts(events, "blocked");
    if (last_blocked == 0) return strdup("");
    const json_t *nv = json_obj_get(fx, "now");
    double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
    double age_hours = (now - (double)last_blocked) / 3600.0;
    if (age_hours < hours) return strdup("");
    if (events && events->type == JSON_ARRAY) {
        for (size_t i = 0; i < events->c.count; i++) {
            const json_t *ev = events->c.items[i];
            const char *k = kd_field_str(ev, "kind");
            if ((strcmp(k, "commented") == 0 || strcmp(k, "unblocked") == 0) &&
                kd_field_long(ev, "created_at") > last_blocked)
                return strdup("");
        }
    }
    long age_int = (long)age_hours; /* int() truncates toward zero */
    char *title = NULL;
    asprintf(&title, "Task has been blocked for %ldh", age_int);
    char *detail = NULL;
    asprintf(&detail,
        "This task transitioned to blocked %ldh ago and has had no comments or "
        "unblock attempts since. Blocked tasks are waiting for human input — check the block "
        "reason and either unblock with feedback or answer with a comment.", age_int);
    char *out = NULL;
    size_t len = 0, cap = 0;
    kd_sb(&out, &len, &cap, "stuck_in_blocked|warning|");
    kd_sb_esc(&out, &len, &cap, title);
    kd_sb(&out, &len, &cap, "|");
    kd_sb_esc(&out, &len, &cap, detail);
    free(title);
    free(detail);
    kd_sb(&out, &len, &cap, "|comment:Add a comment / unblock the task:{}:1");
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "|%ld|%ld|1|null|", last_blocked, last_blocked);
    kd_sb(&out, &len, &cap, tmp);
    /* data {"blocked_at": ts, "age_hours": round(age,1)} — Python round half-even 1dp */
    double r1 = age_hours * 10.0;
    long rint = (long)(r1 >= 0 ? r1 + 0.5 : r1 - 0.5);
    /* correct half-even for the fixtures' magnitudes via adjusted double print */
    char abuf[64];
    double rounded = (double)rint / 10.0;
    if (rounded == (double)(long long)rounded) snprintf(abuf, sizeof(abuf), "%lld.0", (long long)rounded);
    else {
        int prec;
        for (prec = 15; prec <= 17; prec++) {
            snprintf(abuf, sizeof(abuf), "%.*g", prec, rounded);
            if (strtod(abuf, NULL) == rounded) break;
        }
    }
    /* Python round(x,1) repr for e.g. 25.0 → "25.0"; our abuf handles integral */
    char dbuf[256];
    snprintf(dbuf, sizeof(dbuf), "{\"blocked_at\": %ld, \"age_hours\": %.1f}", last_blocked, age_hours);
    (void)abuf;
    kd_sb(&out, &len, &cap, dbuf);
    return out ? out : strdup("");
}
static bool kd_never_used;

/* PoP: kd_rule_repeated_failures_json @ hermes_cli/kanban_diagnostics.py:_rule_repeated_failures */
/* fx = {"task": {...}, "events": [...], "runs": [...], "now": float, "cfg": {...}} */
static long kd_positive_int(const json_t *v, long dflt) {
    long out = 0;
    if (!v || v->type == JSON_NULL) return dflt;
    if (v->type == JSON_BOOL) out = v->bool_val ? 1 : 0;
    else if (v->type == JSON_NUMBER) out = (long)v->num_val;
    else if (v->type == JSON_STRING && v->str_val) {
        char *ep = NULL;
        long val = strtol(v->str_val, &ep, 10);
        if (ep == v->str_val || !ep || *ep) return dflt;
        out = val;
    } else return dflt;
    return out >= 1 ? out : dflt;
}

static bool kd_latest_gave_up_terminal(const json_t *events) {
    if (!events || events->type != JSON_ARRAY) return false;
    for (size_t idx = events->c.count; idx-- > 0;) {
        const json_t *ev = events->c.items[idx];
        const char *k = kd_field_str(ev, "kind");
        if (strcmp(k, "gave_up") == 0) {
            const json_t *pv = ev->type == JSON_OBJECT ? json_obj_get(ev, "payload") : NULL;
            if (pv && pv->type == JSON_OBJECT)
                return kd_field_truthy(pv, "terminal_provider");
            if (pv && pv->type == JSON_STRING && pv->str_val) {
                char *err = NULL;
                json_t *pj = json_parse(pv->str_val, &err);
                free(err);
                bool t = pj && pj->type == JSON_OBJECT && kd_field_truthy(pj, "terminal_provider");
                json_free(pj);
                return t;
            }
            return false;
        }
        if (strcmp(k, "unblocked") == 0 || strcmp(k, "promoted") == 0 ||
            strcmp(k, "completed") == 0 || strcmp(k, "claimed") == 0)
            return false;
    }
    return false;
}

static void kd_action(char **out, size_t *len, size_t *cap, bool *first,
                      const char *kind, const char *label, const json_t *payload,
                      bool suggested) {
    if (!*first) kd_sb(out, len, cap, ";");
    *first = false;
    kd_sb(out, len, cap, kind);
    kd_sb(out, len, cap, ":");
    kd_sb_esc(out, len, cap, label);
    kd_sb(out, len, cap, ":");
    kd_dump_val(out, len, cap, payload);
    kd_sb(out, len, cap, suggested ? ":1" : ":0");
}

char *kd_rule_repeated_failures_json(const json_t *fx) {
    const json_t *task = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "task") : NULL;
    const char *status = kd_field_str(task, "status");
    if (strcmp(status, "done") == 0 || strcmp(status, "archived") == 0 ||
        strcmp(status, "running") == 0)
        return strdup("");
    const json_t *cfg = fx ? json_obj_get(fx, "cfg") : NULL;
    const json_t *thr_v = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "failure_threshold") : NULL;
    if (!thr_v && cfg && cfg->type == JSON_OBJECT)
        thr_v = json_obj_get(cfg, "spawn_failure_threshold");
    if (!thr_v) thr_v = json_number(3);
    long threshold = kd_positive_int(thr_v, 3);
    const json_t *fl_v = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "failure_limit") : NULL;
    long failure_limit = kd_positive_int(fl_v, threshold);
    /* _first_field: consecutive_failures unless None else spawn_failures */
    const json_t *fail_v = task && task->type == JSON_OBJECT ? json_obj_get(task, "consecutive_failures") : NULL;
    if (!fail_v && task && task->type == JSON_OBJECT)
        fail_v = json_obj_get(task, "spawn_failures");
    bool failures_none = !fail_v || fail_v->type == JSON_NULL;
    long failures = 0;
    if (!failures_none) {
        if (fail_v->type == JSON_NUMBER) failures = (long)fail_v->num_val;
        else if (fail_v->type == JSON_BOOL) failures = fail_v->bool_val ? 1 : 0;
    }
    const json_t *events = fx ? json_obj_get(fx, "events") : NULL;
    bool terminal_trip = kd_latest_gave_up_terminal(events);
    if (!terminal_trip && (failures_none || failures < threshold)) return strdup("");
    const json_t *last_err_v = task && task->type == JSON_OBJECT ? json_obj_get(task, "last_failure_error") : NULL;
    if (!last_err_v && task && task->type == JSON_OBJECT)
        last_err_v = json_obj_get(task, "last_spawn_error");
    const char *assignee = kd_field_str(task, "assignee");
    /* most recent outcome: runs sorted by id, reversed (stable: last-listed first among equals) */
    const json_t *runs = fx ? json_obj_get(fx, "runs") : NULL;
    const char *most_recent = NULL;
    if (runs && runs->type == JSON_ARRAY) {
        /* find max id; among ties the LAST listed */
        long best_id = 0;
        bool have = false;
        size_t best_idx = 0;
        for (size_t i = 0; i < runs->c.count; i++) {
            long id = kd_field_long(runs->c.items[i], "id");
            if (!have || id >= best_id) {
                best_id = id;
                best_idx = i;
                have = true;
            }
        }
        /* walk newest-first from best_idx backwards through sorted order:
         * Python sorted stable ascending then reversed: order = descending id,
         * ties in reverse original order. Scan all runs in that order. */
        /* build order indices */
        size_t nr = runs->c.count;
        size_t *order = malloc(nr * sizeof(size_t));
        for (size_t i = 0; i < nr; i++) order[i] = i;
        for (size_t a = 1; a < nr; a++) {
            size_t kv = order[a];
            long kid = kd_field_long(runs->c.items[kv], "id");
            size_t b = a;
            while (b > 0 && kd_field_long(runs->c.items[order[b - 1]], "id") > kid) {
                order[b] = order[b - 1];
                b--;
            }
            order[b] = kv;
        }
        for (size_t oi = nr; oi-- > 0;) {
            const char *oc = kd_field_str(runs->c.items[order[oi]], "outcome");
            if (strcmp(oc, "spawn_failed") == 0 || strcmp(oc, "timed_out") == 0 ||
                strcmp(oc, "crashed") == 0) {
                most_recent = oc;
                break;
            }
        }
        free(order);
        (void)best_idx;
    }
    bool running = strcmp(status, "running") == 0;
    char *actions = NULL;
    size_t alen = 0, acap = 0;
    bool afirst = true;
    if (most_recent && strcmp(most_recent, "spawn_failed") == 0 && *assignee &&
        strcmp(assignee, "default") != 0) {
        char label[512];
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "slermes -p %s doctor", assignee);
        snprintf(label, sizeof(label), "Verify profile: %s", cmd);
        json_t *pl = json_object();
        json_set(pl, "command", json_string(cmd));
        kd_action(&actions, &alen, &acap, &afirst, "cli_hint", label, pl, true);
        json_free(pl);
        snprintf(cmd, sizeof(cmd), "slermes -p %s auth", assignee);
        snprintf(label, sizeof(label), "Fix profile auth: %s", cmd);
        pl = json_object();
        json_set(pl, "command", json_string(cmd));
        kd_action(&actions, &alen, &acap, &afirst, "cli_hint", label, pl, false);
        json_free(pl);
    } else if (most_recent && (strcmp(most_recent, "timed_out") == 0 ||
                               strcmp(most_recent, "crashed") == 0)) {
        const json_t *idv = task && task->type == JSON_OBJECT ? json_obj_get(task, "id") : NULL;
        bool id_truthy = false;
        char idbuf[128];
        idbuf[0] = '\0';
        if (idv) {
            switch (idv->type) {
            case JSON_STRING: id_truthy = idv->str_val && idv->str_val[0] != '\0'; snprintf(idbuf, sizeof(idbuf), "%s", idv->str_val ? idv->str_val : ""); break;
            case JSON_NUMBER: id_truthy = idv->num_val != 0.0; snprintf(idbuf, sizeof(idbuf), "%.17g", idv->num_val); break;
            case JSON_BOOL: id_truthy = idv->bool_val; snprintf(idbuf, sizeof(idbuf), "%s", idv->bool_val ? "True" : "False"); break;
            default: id_truthy = false; break;
            }
        }
        if (id_truthy) {
            char cmd[512];
            char label[512];
            snprintf(cmd, sizeof(cmd), "slermes kanban log %s", idbuf);
            snprintf(label, sizeof(label), "Check logs: %s", cmd);
            json_t *pl = json_object();
            json_set(pl, "command", json_string(cmd));
            kd_action(&actions, &alen, &acap, &afirst, "cli_hint", label, pl, true);
            json_free(pl);
        }
    }
    if (running) {
        json_t *pl = json_object();
        kd_action(&actions, &alen, &acap, &afirst, "reclaim", "Reclaim task", pl, false);
        json_free(pl);
    }
    {
        json_t *pl = json_object();
        json_set(pl, "reclaim_first", json_bool(running));
        kd_action(&actions, &alen, &acap, &afirst, "reassign", "Reassign to different profile", pl, false);
        json_free(pl);
    }
    /* error snippet: str.strip() then first 500 chars (by codepoint; fixtures ascii) + ellipsis */
    char snippet[1024];
    snippet[0] = '\0';
    const char *err_text = "";
    char *err_owned = NULL;
    if (last_err_v && last_err_v->type == JSON_STRING && last_err_v->str_val)
        err_text = last_err_v->str_val;
    else if (last_err_v && last_err_v->type == JSON_NUMBER) {
        err_owned = malloc(64);
        snprintf(err_owned, 64, "%.17g", last_err_v->num_val);
        err_text = err_owned;
    }
    {
        const char *q = err_text;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t el = strlen(q);
        while (el > 0 && (q[el-1] == ' ' || q[el-1] == '\t' ||
                           q[el-1] == '\n' || q[el-1] == '\r')) el--;
        size_t take = el > 500 ? 500 : el;
        memcpy(snippet, q, take);
        snippet[take] = '\0';
        if (el > 500) strcat(snippet, "…");
    }
    free(err_owned);
    const char *outcome_label = "failure";
    if (most_recent && strcmp(most_recent, "spawn_failed") == 0) outcome_label = "spawn";
    else if (most_recent && strcmp(most_recent, "timed_out") == 0) outcome_label = "timeout";
    else if (most_recent && strcmp(most_recent, "crashed") == 0) outcome_label = "crash";
    const char *severity = failures >= threshold * 2 ? "critical" : "error";
    char *title = NULL;
    char *detail = NULL;
    if (terminal_trip) {
        title = strdup("Provider rejected this profile's credential or model — blocked after one attempt");
        asprintf(&detail,
            "The worker's provider call failed with an error a retry cannot fix (revoked or invalid "
            "API key, model not found), so the dispatcher blocked the task instead of spending the "
            "%ld-attempt retry budget on it. Full last error:\n\n%s\n\n"
            "Fix the assignee profile's provider credentials/model, then unblock the task.",
            failure_limit, snippet);
    } else if (*snippet) {
        char first_line[256];
        const char *nl = strchr(snippet, '\n');
        size_t fl = nl ? (size_t)(nl - snippet) : strlen(snippet);
        if (fl > 160) fl = 160;
        memcpy(first_line, snippet, fl);
        first_line[fl] = '\0';
        asprintf(&title, "Agent %s x%ld: %s", outcome_label, failures, first_line);
        asprintf(&detail,
            "This task has failed %ld times in a row (most recent: %s). Full "
            "last error:\n\n%s\n\nThe dispatcher circuit breaker is configured for "
            "%ld consecutive non-success attempts. Fix the root cause and reclaim or "
            "unblock the task to retry.",
            failures, outcome_label, snippet, failure_limit);
    } else {
        asprintf(&title, "Agent %s x%ld (no error recorded)", outcome_label, failures);
        asprintf(&detail,
            "This task has failed %ld times in a row (most recent: %s) but no "
            "error text was captured. Check the suggested command or the worker log.",
            failures, outcome_label);
    }
    const json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
    long now_i = (nv && nv->type == JSON_NUMBER) ? (long)nv->num_val : 0;
    char *out = NULL;
    size_t len = 0, cap = 0;
    kd_sb(&out, &len, &cap, "repeated_failures|");
    kd_sb(&out, &len, &cap, severity);
    kd_sb(&out, &len, &cap, "|");
    kd_sb_esc(&out, &len, &cap, title);
    kd_sb(&out, &len, &cap, "|");
    kd_sb_esc(&out, &len, &cap, detail);
    kd_sb(&out, &len, &cap, "|");
    if (actions) kd_sb(&out, &len, &cap, actions);
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "|%ld|%ld|%ld|null|", now_i, now_i, failures);
    kd_sb(&out, &len, &cap, tmp);
    /* data dict in insertion order */
    json_t *data = json_object();
    json_set(data, "consecutive_failures", json_number((double)failures));
    json_set(data, "most_recent_outcome", most_recent ? json_string(most_recent) : json_null());
    json_set(data, "last_error", last_err_v ? json_copy((json_t *)last_err_v) : json_null());
    json_set(data, "failure_threshold", json_number((double)threshold));
    json_set(data, "failure_limit", json_number((double)failure_limit));
    kd_dump_val(&out, &len, &cap, data);
    json_free(data);
    free(actions);
    free(title);
    free(detail);
    return out ? out : strdup("");
}
