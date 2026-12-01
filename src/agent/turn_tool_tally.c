/* turn_tool_tally.c — port of agent/turn_tool_tally.py.
 *
 * Why the module exists (docstring + comments in the reference): a turn in which every tool call was refused before it
 * ran did no work even though the agent wrote a fluent answer, and one malformed call beside one refused call must not
 * read as "every call refused". So an attempt is booked BEFORE the call runs, and only positive evidence of a refusal
 * (middleware blocked it, or the terminal guards' own JSON envelope) is booked as refused.
 */
#include "turn_tool_tally.h"
#include <stdlib.h>
#include <string.h>

static int ttt_is_numlike(const json_t *v) {
    return v && (v->type == JSON_NUMBER || v->type == JSON_BOOL);
}

static double ttt_num(const json_t *v) {
    if (!v) return 0.0;
    if (v->type == JSON_BOOL) return v->bool_val ? 1.0 : 0.0;
    return v->num_val;
}

json_t *ttt_tally_of(const json_t *agent) {
    if (!agent || agent->type != JSON_OBJECT) return NULL;
    json_t *t = json_obj_get(agent, TTT_TALLY_KEY);
    if (!t || t->type != JSON_OBJECT) return NULL;      /* getattr(agent, key, None) is None */
    return t;
}

json_t *ttt_reset(json_t *agent) {
    if (!agent || agent->type != JSON_OBJECT) return NULL;
    json_t *tally = json_object();
    if (!tally) return NULL;
    json_set(tally, "attempted", json_number(0));
    json_set(tally, "refused", json_number(0));
    json_set(tally, "refused_names", json_array());
    json_t *old = json_obj_get(agent, TTT_TALLY_KEY);   /* json_set owns its value: replace, never re-free */
    (void)old;
    json_set(agent, TTT_TALLY_KEY, tally);
    return ttt_tally_of(agent);
}

json_t *ttt_count_attempt(json_t *agent) {
    json_t *tally = ttt_tally_of(agent);
    if (!tally) return NULL;
    json_t *a = json_obj_get(tally, "attempted");
    double n = ttt_is_numlike(a) ? ttt_num(a) : 0.0;
    json_set(tally, "attempted", json_number(n + 1.0));
    return tally;
}

json_t *ttt_export(json_t *agent, json_t *result) {
    json_t *tally = ttt_tally_of(agent);
    if (!result || result->type != JSON_OBJECT) return result;      /* isinstance(result, dict) */
    if (!tally) return result;
    json_t *a = json_obj_get(tally, "attempted");
    if (!(ttt_is_numlike(a) && ttt_num(a) > 0.0)) return result;
    json_t *r = json_obj_get(tally, "refused");
    json_set(result, "tool_calls_attempted", json_number(ttt_num(a)));
    json_set(result, "tool_calls_refused", json_number(ttt_is_numlike(r) ? ttt_num(r) : 0.0));
    json_t *names = json_obj_get(tally, "refused_names");
    json_t *copy = json_array();
    if (names && names->type == JSON_ARRAY) {
        size_t n = json_len(names);
        for (size_t i = 0; i < n; i++) {
            json_t *v = json_get(names, i);
            if (v && v->type == JSON_STRING && v->str_val) json_append(copy, json_string(v->str_val));
        }
    }
    json_set(result, "tool_calls_refused_names", copy);
    return result;
}

/* result.lstrip().startswith("{") -- lstrip() drops all whitespace, and the length check is on the string. */
static int ttt_is_blocked_envelope(const char *s) {
    const char *p = s;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\v' || *p == '\f') p++;
    return *p == '{';
}

int ttt_guard_refused(const char *name, const json_t *result) {
    if (!name || strcmp(name, "terminal") != 0) return 0;
    if (!result || result->type != JSON_STRING || !result->str_val) return 0;
    if (strlen(result->str_val) >= (size_t)TTT_MAX_RESULT) return 0;
    if (!ttt_is_blocked_envelope(result->str_val)) return 0;
    json_t *body = json_parse(result->str_val, NULL);
    if (!body) return 0;                                /* json.loads -> ValueError */
    int verdict = 0;
    if (body->type == JSON_OBJECT) {
        json_t *output = json_obj_get(body, "output");
        json_t *code = json_obj_get(body, "exit_code");
        json_t *err = json_obj_get(body, "error");
        json_t *status = json_obj_get(body, "status");
        json_t *pending = json_obj_get(body, "approval_pending");
        int out_empty = output && output->type == JSON_STRING && output->str_val && output->str_val[0] == '\0';
        /* exit_code in (-1, 1): equality, so -1.0 and True (== 1) count, exactly as Python's `in` does. */
        int code_ok = ttt_is_numlike(code) && (ttt_num(code) == -1.0 || ttt_num(code) == 1.0);
        int err_present = err != NULL;
        int status_ok = status && status->type == JSON_STRING && status->str_val &&
                        (strcmp(status->str_val, "blocked") == 0 ||
                         strcmp(status->str_val, "pending_approval") == 0);
        int pending_true = pending && pending->type == JSON_BOOL && pending->bool_val;   /* `is True` */
        verdict = out_empty && code_ok && err_present && (status_ok || pending_true);
    }
    json_free(body);
    return verdict;
}

static void ttt_note_name(json_t *tally, const char *name) {
    json_t *names = json_obj_get(tally, "refused_names");
    if (!names || names->type != JSON_ARRAY || !name) return;
    size_t n = json_len(names);
    for (size_t i = 0; i < n; i++) {
        json_t *v = json_get(names, i);
        if (v && v->type == JSON_STRING && v->str_val && strcmp(v->str_val, name) == 0) return;
    }
    if (n < (size_t)TTT_MAX_NAMES) json_append(names, json_string(name));
}

json_t *ttt_tracked_step(json_t *agent, const char *function_name, const json_t *state) {
    json_t *tally = ttt_count_attempt(agent);           /* booked whether or not the call refuses */
    if (!tally) return NULL;
    json_t *blocked = state && state->type == JSON_OBJECT ? json_obj_get(state, "blocked") : NULL;
    int is_blocked = blocked && blocked->type == JSON_BOOL && blocked->bool_val;
    json_t *result = state && state->type == JSON_OBJECT ? json_obj_get(state, "result") : NULL;
    if (is_blocked || ttt_guard_refused(function_name, result)) {
        json_t *r = json_obj_get(tally, "refused");
        double n = ttt_is_numlike(r) ? ttt_num(r) : 0.0;
        json_set(tally, "refused", json_number(n + 1.0));
        ttt_note_name(tally, function_name);
    }
    return tally;
}
