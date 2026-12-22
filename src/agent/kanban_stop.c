/*
 * kanban_stop.c — canonical C11 port of agent/kanban_stop.py.
 */

#include "slermes_json.h"
#include <stdbool.h>
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_kanban_stop_kanban_stop_nudge_enabled @ agent/kanban_stop.py:kanban_stop_nudge_enabled */
int agent_kanban_stop_kanban_stop_nudge_enabled(const char *arg) {
    /* Python: nudge off unless task set; explicit 0/false/no/off disables.
     * Arg = "nudge_env\ttask". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *nudge = arg;
    const char *task = tab ? tab + 1 : "";
    if (nudge[0] && (strcmp(nudge, "0") == 0 || strcasecmp(nudge, "false") == 0 ||
        strcasecmp(nudge, "no") == 0 || strcasecmp(nudge, "off") == 0)) { printf("0\n"); return 0; }
    printf("%d\n", task[0] ? 1 : 0);
    return 0;
}

/* PoP: agent_kanban_stop_u_tool_call_name @ agent/kanban_stop.py:_tool_call_name */
int agent_kanban_stop_u_tool_call_name(const char *arg) {
    /* Python: tool_call dict/attr -> function.name then name. Arg = JSON. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *tc = json_parse(arg, NULL);
    if (!tc || !json_is_object(tc)) {
        if (tc) json_free(tc);
        printf("\n");
        return 0;
    }
    json_t *fn = json_obj_get(tc, "function");
    const char *name = "";
    if (fn && json_is_object(fn)) name = json_get_str(fn, "name", "");
    if (!*name) name = json_get_str(tc, "name", "");
    printf("%s\n", name);
    json_free(tc);
    return 0;
}

/* PoP: agent_kanban_stop_session_called_kanban_terminal @ agent/kanban_stop.py:session_called_kanban_terminal */
int agent_kanban_stop_session_called_kanban_terminal(const char *arg) {
    /* Python: scan messages for terminal kanban tool calls. Arg =
     * "messages_json\tterminal_tools". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    json_t *msgs = json_parse(arg, NULL);
    if (!msgs || !json_is_array(msgs)) {
        if (msgs) json_free(msgs);
        printf("0\n");
        return 0;
    }
    const char *tools = t1 ? t1 + 1 : "";
    size_t n = json_array_size(msgs);
    for (size_t i = 0; i < n; i++) {
        json_t *m = json_array_get(msgs, i);
        if (!m || !json_is_object(m)) continue;
        const char *role = json_get_str(m, "role", "");
        if (strcmp(role, "assistant") == 0) {
            json_t *tcs = json_obj_get(m, "tool_calls");
            if (tcs && json_is_array(tcs)) {
                size_t tn = json_array_size(tcs);
                for (size_t j = 0; j < tn; j++) {
                    json_t *tc = json_array_get(tcs, j);
                    if (!tc) continue;
                    json_t *fn = json_obj_get(tc, "function");
                    const char *name = fn ? json_get_str(fn, "name", "") : "";
                    if (!name[0]) name = json_get_str(tc, "name", "");
                    const char *tp = tools;
                    while (*tp) {
                        const char *tt = strchr(tp, '\t');
                        size_t tl = tt ? (size_t)(tt - tp) : strlen(tp);
                        if (tl == strlen(name) && strncmp(tp, name, tl) == 0) { printf("1\n"); json_free(msgs); return 0; }
                        tp = tt ? tt + 1 : tp + tl;
                    }
                }
            }
        } else if (strcmp(role, "tool") == 0) {
            const char *name = json_get_str(m, "name", "");
            const char *tp = tools;
            while (*tp) {
                const char *tt = strchr(tp, '\t');
                size_t tl = tt ? (size_t)(tt - tp) : strlen(tp);
                if (tl == strlen(name) && strncmp(tp, name, tl) == 0) { printf("1\n"); json_free(msgs); return 0; }
                tp = tt ? tt + 1 : tp + tl;
            }
        }
    }
    json_free(msgs);
    printf("0\n");
    return 0;
}

/* PoP: agent_kanban_stop_build_kanban_stop_nudge @ agent/kanban_stop.py:build_kanban_stop_nudge */
int agent_kanban_stop_build_kanban_stop_nudge(const char *arg) {
    /* Python: protocol-violation nudge. Arg =
     * "enabled\tattempts\tmax\tterminal_called\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    int enabled = arg[0] == '1';
    int attempts = t1 && t1[1] == '1';
    int max_reached = t2 && t2[1] == '1';
    int terminal_called = t3 && t3[1] == '1';
    int state = t4 && t4[1] == '1';
    if (!enabled || attempts || max_reached || terminal_called || !state) { printf("\n"); return 0; }
    printf("[System: You are a Slermes kanban worker. A plain-text reply is NOT a terminal state for the board.\nCall `kanban_complete` / `kanban_block` immediately.]\n");
    return 0;
}

/* ── Fixture-shaped pure ports ─────────────────────────────────────── */

static void ks_strip_lower(char *dst, size_t dstsz, const char *src) {
    const unsigned char *q = (const unsigned char *)(src ? src : "");
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' || *q == 11 || *q == 12) q++;
    size_t n = strlen((const char *)q);
    while (n > 0) {
        unsigned char c = q[n - 1];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 11 || c == 12) n--;
        else break;
    }
    size_t i = 0;
    for (; i < n && i + 1 < dstsz; i++) {
        unsigned char c = q[i];
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        dst[i] = (char)c;
    }
    dst[i] = '\0';
}

static const char *ks_str(const json_t *obj, const char *key) {
    const json_t *v = obj && obj->type == JSON_OBJECT ? json_obj_get(obj, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

/* Python str(value or "") for scalars used by _tool_call_name. */
static void ks_py_str_or_empty(char *dst, size_t dstsz, const json_t *v) {
    if (!v || v->type == JSON_NULL) { dst[0] = '\0'; return; }
    if (v->type == JSON_STRING) { snprintf(dst, dstsz, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(dst, dstsz, "%s", v->bool_val ? "True" : ""); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val)
            snprintf(dst, dstsz, "%lld", (long long)v->num_val);
        else
            snprintf(dst, dstsz, "%.15g", v->num_val);
        return;
    }
    dst[0] = '\0';
}

/* PoP: ks_tool_call_name @ agent/kanban_stop.py:_tool_call_name (dict arm) */
char *ks_tool_call_name(const json_t *tc) {
    char buf[1024];
    buf[0] = '\0';
    if (tc && tc->type == JSON_OBJECT) {
        const json_t *fn = json_obj_get(tc, "function");
        const json_t *namev = NULL;
        if (fn && fn->type == JSON_OBJECT) namev = json_obj_get(fn, "name");
        else namev = json_obj_get(tc, "name");
        /* (name or "") : falsy name (null/false/0/"") -> "" */
        int falsy = !namev || namev->type == JSON_NULL ||
                    (namev->type == JSON_BOOL && !namev->bool_val) ||
                    (namev->type == JSON_NUMBER && namev->num_val == 0.0) ||
                    (namev->type == JSON_STRING && !(namev->str_val && namev->str_val[0]));
        if (!falsy) ks_py_str_or_empty(buf, sizeof(buf), namev);
    }
    return strdup(buf);
}

static const char *const KS_TERMINAL[] = {
    "kanban_complete", "kanban_request_review", "kanban_block",
    "kanban_request_changes", "kanban_schedule", NULL,
};

static bool ks_is_terminal(const char *name) {
    if (!name) return false;
    for (int i = 0; KS_TERMINAL[i]; i++)
        if (strcmp(name, KS_TERMINAL[i]) == 0) return true;
    return false;
}

/* PoP: ks_session_called_terminal @ agent/kanban_stop.py:session_called_kanban_terminal */
bool ks_session_called_terminal(const json_t *messages) {
    if (!messages || messages->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < messages->c.count; i++) {
        json_t *msg = messages->c.items[i];
        if (!msg || msg->type != JSON_OBJECT) continue;
        const char *role = ks_str(msg, "role");
        if (role && strcmp(role, "assistant") == 0) {
            const json_t *tcs = json_obj_get(msg, "tool_calls");
            if (tcs && tcs->type == JSON_ARRAY) {
                for (size_t k = 0; k < tcs->c.count; k++) {
                    char *nm = ks_tool_call_name(tcs->c.items[k]);
                    bool hit = ks_is_terminal(nm);
                    free(nm);
                    if (hit) return true;
                }
            }
        }
        if (role && strcmp(role, "tool") == 0) {
            char buf[1024];
            ks_py_str_or_empty(buf, sizeof(buf), json_obj_get(msg, "name"));
            if (ks_is_terminal(buf)) return true;
        }
    }
    return false;
}

/* PoP: ks_nudge_enabled_json @ agent/kanban_stop.py:kanban_stop_nudge_enabled */
/* fx = {"nudge_env": str|null, "task": str|null, "dispatcher": bool} */
bool ks_nudge_enabled_json(const json_t *fx) {
    char norm[256];
    ks_strip_lower(norm, sizeof(norm), ks_str(fx, "nudge_env"));
    if (strcmp(norm, "0") == 0 || strcmp(norm, "false") == 0 ||
        strcmp(norm, "no") == 0 || strcmp(norm, "off") == 0)
        return false;
    const json_t *dv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "dispatcher") : NULL;
    bool dispatcher = !dv || dv->type != JSON_BOOL || dv->bool_val;
    if (!dispatcher) return false;
    char task[1024];
    ks_strip_lower(task, sizeof(task), ks_str(fx, "task"));
    /* owned_kanban_task: strip only (case preserved irrelevant for bool) */
    return task[0] != '\0';
}

/* PoP: ks_build_nudge_json @ agent/kanban_stop.py:build_kanban_stop_nudge */
/* fx = {"messages": [...], "attempts": int, "max_attempts": int,
 *       "task_id": str|null, "env_task": str|null, "dispatcher": bool,
 *       "nudge_env": str|null}. Returns NULL when the guard passes. */
char *ks_build_nudge_json(const json_t *fx) {
    const json_t *env_fx = json_object();
    json_set(env_fx, "nudge_env", json_copy(json_obj_get(fx, "nudge_env")));
    json_set(env_fx, "task", json_copy(json_obj_get(fx, "env_task")));
    json_set(env_fx, "dispatcher", json_copy(json_obj_get(fx, "dispatcher")));
    bool enabled = ks_nudge_enabled_json(env_fx);
    json_free(env_fx);
    if (!enabled) return NULL;
    const json_t *av = json_obj_get(fx, "attempts");
    long attempts = (av && av->type == JSON_NUMBER) ? (long)av->num_val : 0;
    const json_t *mv = json_obj_get(fx, "max_attempts");
    long max_attempts = (mv && mv->type == JSON_NUMBER) ? (long)mv->num_val : 2;
    if (attempts >= max_attempts) return NULL;
    if (ks_session_called_terminal(json_obj_get(fx, "messages"))) return NULL;
    char tid_raw[1024];
    const char *t1 = ks_str(fx, "task_id");
    const char *t2 = ks_str(fx, "env_task");
    const char *src = (t1 && t1[0]) ? t1 : (t2 ? t2 : "");
    {
        const unsigned char *q = (const unsigned char *)src;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t n = strlen((const char *)q);
        while (n > 0 && (q[n-1] == ' ' || q[n-1] == '\t' || q[n-1] == '\n' || q[n-1] == '\r')) n--;
        if (n >= sizeof(tid_raw)) n = sizeof(tid_raw) - 1;
        memcpy(tid_raw, q, n);
        tid_raw[n] = '\0';
    }
    const char *tid = tid_raw[0] ? tid_raw : "this task";
    const char *head =
        "[System: You are a Slermes kanban worker. A plain-text reply is NOT a "
        "terminal state for the board.\n\n";
    const char *mid1 = " has not been handed off: this session made no terminal board "
        "call (`kanban_complete` / `kanban_request_review` / `kanban_block`). Ending now "
        "causes a protocol violation (clean exit with the card still `running`).\n\n";
    const char *tail =
        "Do this immediately in your next response \xe2\x80\x94 do not narrate intent:\n"
        "1. Finish any remaining deliverable (write the required file(s) now).\n"
        "2. Call `kanban_complete(summary=..., artifacts=[...])` if the work is done "
        "and needs no review, `kanban_request_review(summary=...)` if it is a code "
        "change that needs same-card review, OR `kanban_block(reason=...)` if you are "
        "blocked. Reviewers approve with `kanban_complete` or send the card back with "
        "`kanban_request_changes(reason=...)`.\n\n"
        "Never end a turn with only a promise of future action. Repeated "
        "protocol violations will block this task and require manual intervention.]";
    size_t need = strlen(head) + strlen("Task `") + strlen(tid) + strlen("`") +
                  strlen(mid1) + strlen(tail) + 1;
    char *out = malloc(need);
    if (!out) return NULL;
    snprintf(out, need, "%sTask `%s`%s%s", head, tid, mid1, tail);
    return out;
}
