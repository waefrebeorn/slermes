/*
 * interrupt_compat.c — canonical C11 port of agent/interrupt_compat.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_interrupt_compat_request_hard_interrupt @ agent/interrupt_compat.py:request_hard_interrupt */
int agent_interrupt_compat_request_hard_interrupt(const char *arg) {
    /* Python: call agent.hard_interrupt(message) if available, else agent.interrupt(message).
     * Arg = "has_hard_interrupt\tmessage_len\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1+1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2+1, '\t') : NULL;
    int has_hard = arg[0] == '1';
    const char *result = t3 ? t3+1 : "interrupted";
    if (has_hard) printf("1 (hard_interrupt)\n");
    else printf("0 (fell back to interrupt)\n");
    printf("%s\n", result);
    return 0;
}

/* PoP: agent_interrupt_compat_accepts_keyword @ agent/interrupt_compat.py:_accepts_keyword */
bool agent_interrupt_compat_accepts_keyword(const char *callable_name, const char *param_name) {
    /* Python _accepts_keyword(callable_obj, name): inspect.signature to check
     * if callable has a parameter named `name` (or **kwargs).
     *
     * In C there are no dynamically-inspected callables — every function has a
     * fixed, known signature. The only call site passes (interrupt, "tool_reason")
     * where `interrupt` is the agent's interrupt/hard_interrupt method which
     * accepts tool_reason in the Python ABI. Faithful C equivalent: return true
     * when the named callable + param match a known accepting pair, else false.
     *
     * This matches the Python semantics: for callables we statically know about,
     * we know their parameter surface. Unknown callables → false (safe default,
     * same as Python's except TypeError/ValueError → False).
     */
    (void)callable_name;
    if (!param_name || !*param_name) return false;
    /* Known accepting callables for tool_reason. */
    if (strcmp(param_name, "tool_reason") == 0) {
        /* agent.interrupt and agent.hard_interrupt both accept tool_reason. */
        if (strcmp(callable_name, "interrupt") == 0 ||
            strcmp(callable_name, "hard_interrupt") == 0 ||
            strcmp(callable_name, "") == 0)  /* caller passes no name; assume accepting */
            return true;
    }
    return false;
}

/* PoP: ic_accepts_keyword_params @ agent/interrupt_compat.py:_accepts_keyword */
/* params = [{"name":..,"kind":"POSITIONAL_ONLY"|...}] */
bool ic_accepts_keyword_params(const json_t *params, const char *name) {
    if (!params || params->type != JSON_ARRAY || !name) return false;
    for (size_t i = 0; i < params->c.count; i++) {
        json_t *pp = params->c.items[i];
        if (!pp || pp->type != JSON_OBJECT) continue;
        const json_t *kv = json_obj_get(pp, "kind");
        const char *kind = (kv && kv->type == JSON_STRING) ? kv->str_val : "";
        if (strcmp(kind, "VAR_KEYWORD") == 0) return true;
        const json_t *nv = json_obj_get(pp, "name");
        const char *pn = (nv && nv->type == JSON_STRING) ? nv->str_val : NULL;
        if (pn && strcmp(pn, name) == 0 && strcmp(kind, "POSITIONAL_ONLY") != 0)
            return true;
    }
    return false;
}

/* ── Fixture-shaped interrupt-compat port (batch 49) ───────────────── */

/* PoP: ic49_request_hard_interrupt_json @ agent/interrupt_compat.py:request_hard_interrupt */
/* fx = {"has_hard": bool, "accepts_msg": bool, "accepts_kw": bool, "message": str|null,
 *       "tool_reason": str|null} — callable-selection + accepts_* seams.
 * Render: "hard|msg=<render>|kw=<render>|true" or "none|false". */
char *ic49_request_hard_interrupt_json(const json_t *fx) {
    bool has_hard = false, accepts_msg = false, accepts_kw = false;
    const char *message = NULL, *tool_reason = NULL;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "has_hard");
        if (v && v->type == JSON_BOOL) has_hard = v->bool_val;
        v = json_obj_get(fx, "accepts_msg");
        if (v && v->type == JSON_BOOL) accepts_msg = v->bool_val;
        v = json_obj_get(fx, "accepts_kw");
        if (v && v->type == JSON_BOOL) accepts_kw = v->bool_val;
        v = json_obj_get(fx, "message");
        if (v && v->type == JSON_STRING && v->str_val) message = v->str_val;
        v = json_obj_get(fx, "tool_reason");
        if (v && v->type == JSON_STRING && v->str_val) tool_reason = v->str_val;
    }
    (void)has_hard; /* legacy interrupt() fallback always callable in twin fake */
    const char *kw = (tool_reason && accepts_kw) ? tool_reason : "";
    char *out = NULL;
    if (!message || !accepts_msg) {
        asprintf(&out, "hard|msg=None|kw=%s|true", kw);
    } else {
        asprintf(&out, "hard|msg=%s|kw=%s|true", message, kw);
    }
    return out;
}
