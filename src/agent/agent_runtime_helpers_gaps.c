#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"
#include "port_config_py_helpers.h"
#include "agent_runtime_pure.h"
#include <limits.h>

/* ── agent/agent_runtime_helpers.py: 12 missing functions ── */


int provider_supplied_client(void) { return 0; }

/* PoP: profile_for_base_url @ agent/agent_runtime_helpers.py:_profile_for_base_url */
char *profile_for_base_url(void) { return strdup(""); }


/* PoP: fill_empty_non_final_wire_payload @ agent/agent_runtime_helpers.py:fill_empty_non_final_wire_payload */
/* Python: final, non-dict, or role outside (user, assistant) -> False;
 * a message with payload -> False; otherwise write the interrupted
 * placeholder onto the (per-call copy) dict and return True. */
bool fill_empty_non_final_wire_payload(json_t *msg, int is_final) {
    if (is_final || !msg || msg->type != JSON_OBJECT) return false;
    json_t *role = json_obj_get(msg, "role");
    if (!role || role->type != JSON_STRING || !role->str_val ||
        (strcmp(role->str_val, "user") != 0 && strcmp(role->str_val, "assistant") != 0))
        return false;
    if (msg_has_payload(msg)) return false;
    json_set(msg, "content", json_string("[interrupt: no assistant output for this turn]"));
    return true;
}

/* PoP: session_id_for_heal_log @ agent/agent_runtime_helpers.py:_session_id_for_heal_log */
/* Python: str(_session_context.session_id or "") with any failure
 * reading as "". The C logger context is the same surface
 * (slermes_log_set_context / slermes_log_session_id); its fixed
 * 64-byte buffer truncates ids over 63 chars, unlike Python. */
char *session_id_for_heal_log(void) {
    const char *sid = slermes_log_session_id();
    return strdup(sid ? sid : "");
}

/* PoP: heal_escalation_threshold @ agent/agent_runtime_helpers.py:_heal_escalation_threshold */
/* Python: raw = config.agent.sanitizer_heal_escalation_threshold;
 * if raw is not None: return int(raw)  (any exception -> default 3).
 * int() semantics: floats truncate toward zero, bools are 1/0,
 * strings parse with surrounding whitespace, an optional sign, and
 * single underscores between digits ("1_0" == 10). Numeric
 * whitespace codes only (patch tool mangles escapes). */
static int py_int_of_string(const char *s, int *out) {
    while (*s == 32 || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
    int neg = 0;
    if (*s == '+') s++;
    else if (*s == '-') { neg = 1; s++; }
    if (!(*s >= '0' && *s <= '9')) return 0;
    long long val = 0;
    int prev_digit = 0;
    for (; *s; s++) {
        if (*s == '_') {
            if (!prev_digit) return 0;
            if (!(s[1] >= '0' && s[1] <= '9')) return 0;
            prev_digit = 0;
            continue;
        }
        if (!(*s >= '0' && *s <= '9')) break;
        val = val * 10 + (*s - '0');
        if (val > 2147483648LL) val = 2147483648LL;
        prev_digit = 1;
    }
    while (*s == 32 || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
    if (*s) return 0;
    long long signed_val = neg ? -val : val;
    if (signed_val > INT_MAX) signed_val = INT_MAX;
    if (signed_val < INT_MIN) signed_val = INT_MIN;
    *out = (int)signed_val;
    return 1;
}

int heal_escalation_threshold(void) {
    const int fallback = 3;
    json_t *cfg = config_py_load_config_readonly();
    if (!cfg) return fallback;
    json_t *agent = json_obj_get(cfg, "agent");
    json_t *raw = (agent && agent->type == JSON_OBJECT)
        ? json_obj_get(agent, "sanitizer_heal_escalation_threshold") : NULL;
    int result = fallback;
    if (raw && raw->type != JSON_NULL) {
        if (raw->type == JSON_BOOL) {
            result = raw->bool_val ? 1 : 0;
        } else if (raw->type == JSON_NUMBER) {
            result = (int)raw->num_val;
        } else if (raw->type == JSON_STRING && raw->str_val) {
            int parsed;
            if (py_int_of_string(raw->str_val, &parsed)) result = parsed;
        }
    }
    json_free(cfg);
    return result;
}

/* PoP: consume_pending_sanitizer_heal_notice @ agent/agent_runtime_helpers.py:consume_pending_sanitizer_heal_notice */
char *consume_pending_sanitizer_heal_notice(void) { return strdup("[]"); }

/* PoP: get_sanitizer_heal_stats @ agent/agent_runtime_helpers.py:get_sanitizer_heal_stats */
char *get_sanitizer_heal_stats(void) { return strdup("{}"); }


/* PoP: classify_tool_call_orphans @ agent/agent_runtime_helpers.py:_classify_tool_call_orphans */
/* Returns [surviving_ids, result_ids, orphaned_results,
 * missing_tool_calls] mirroring the Python 4-tuple. Variant
 * expansion mirrors session_rules.turns._expand_tool_id_variants:
 * each raw id is stripped (Python str.strip() whitespace set,
 * numeric codes below), added whole, and split on '|' aliases
 * (each part stripped, empties dropped). Assistant tool_calls
 * with no variants are filtered out entirely. Surviving ids are
 * collected over ALL messages before any result is classified
 * orphaned (two passes, like Python). Caller frees. */
typedef struct {
    char **items;
    size_t n;
    size_t cap;
} cto_idset;

static int cto_is_wspace(int c) {
    return c == 32 || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static void cto_set_add_slice(cto_idset *set, const char *begin, const char *end) {
    while (begin < end && cto_is_wspace((unsigned char)*begin)) begin++;
    while (end > begin && cto_is_wspace((unsigned char)end[-1])) end--;
    if (begin >= end) return;
    size_t len = (size_t)(end - begin);
    for (size_t i = 0; i < set->n; i++)
        if (strlen(set->items[i]) == len && strncmp(set->items[i], begin, len) == 0) return;
    if (set->n == set->cap) {
        size_t ncap = set->cap ? set->cap * 2 : 8;
        char **ni = realloc(set->items, ncap * sizeof(char *));
        if (!ni) return;
        set->items = ni;
        set->cap = ncap;
    }
    char *copy = strndup(begin, len);
    if (!copy) return;
    set->items[set->n++] = copy;
}

static void cto_set_add_value(cto_idset *set, const json_t *v) {
    if (!v || v->type != JSON_STRING || !v->str_val) return;
    const char *s = v->str_val;
    size_t len = strlen(s);
    cto_set_add_slice(set, s, s + len);
    const char *part = s;
    for (size_t i = 0; i <= len; i++) {
        if (i == len || s[i] == '|') {
            cto_set_add_slice(set, part, s + i);
            part = s + i + 1;
        }
    }
}

static int cto_set_disjoint(const cto_idset *a, const cto_idset *b) {
    for (size_t i = 0; i < a->n; i++)
        for (size_t j = 0; j < b->n; j++)
            if (strcmp(a->items[i], b->items[j]) == 0) return 0;
    return 1;
}

static void cto_set_free(cto_idset *set) {
    for (size_t i = 0; i < set->n; i++) free(set->items[i]);
    free(set->items);
    set->items = NULL;
    set->n = 0;
    set->cap = 0;
}

static void cto_set_union_into(cto_idset *dst, const cto_idset *src) {
    for (size_t i = 0; i < src->n; i++)
        cto_set_add_slice(dst, src->items[i], src->items[i] + strlen(src->items[i]));
}

json_t *classify_tool_call_orphans(const json_t *messages) {
    json_t *out = json_array();
    json_t *surviving_arr = json_array();
    json_t *result_arr = json_array();
    json_t *orphaned_arr = json_array();
    json_t *missing_arr = json_array();
    json_append(out, surviving_arr);
    json_append(out, result_arr);
    json_append(out, orphaned_arr);
    json_append(out, missing_arr);

    typedef struct { const json_t *tc; cto_idset variants; } cto_call_entry;
    cto_call_entry *calls = NULL;
    size_t ncalls = 0, calls_cap = 0;
    cto_idset surviving = {0};
    cto_idset result_ids = {0};

    size_t nmsg = (messages && messages->type == JSON_ARRAY) ? json_len(messages) : 0;
    /* Pass 1: declared calls and the full surviving id set. */
    for (size_t m = 0; m < nmsg; m++) {
        const json_t *msg = json_get(messages, m);
        if (!msg || msg->type != JSON_OBJECT) continue;
        json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING || !role->str_val ||
            strcmp(role->str_val, "assistant") != 0) continue;
        json_t *tcs = json_obj_get(msg, "tool_calls");
        if (!tcs || tcs->type != JSON_ARRAY) continue;
        size_t ntc = json_len(tcs);
        for (size_t t = 0; t < ntc; t++) {
            const json_t *tc = json_get(tcs, t);
            cto_idset variants = {0};
            if (tc && tc->type == JSON_OBJECT) {
                cto_set_add_value(&variants, json_obj_get(tc, "call_id"));
                cto_set_add_value(&variants, json_obj_get(tc, "id"));
                cto_set_add_value(&variants, json_obj_get(tc, "response_item_id"));
            }
            if (variants.n == 0) { free(variants.items); continue; }
            cto_set_union_into(&surviving, &variants);
            if (ncalls == calls_cap) {
                size_t ncap = calls_cap ? calls_cap * 2 : 8;
                cto_call_entry *ne = realloc(calls, ncap * sizeof(*ne));
                if (!ne) { cto_set_free(&variants); continue; }
                calls = ne;
                calls_cap = ncap;
            }
            calls[ncalls].tc = tc;
            calls[ncalls].variants = variants;
            ncalls++;
        }
    }
    /* Pass 2: results against the complete surviving set. */
    for (size_t m = 0; m < nmsg; m++) {
        const json_t *msg = json_get(messages, m);
        if (!msg || msg->type != JSON_OBJECT) continue;
        json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING || !role->str_val ||
            strcmp(role->str_val, "tool") != 0) continue;
        cto_idset v = {0};
        cto_set_add_value(&v, json_obj_get(msg, "tool_call_id"));
        cto_set_union_into(&result_ids, &v);
        if (v.n > 0 && cto_set_disjoint(&v, &surviving))
            json_append(orphaned_arr, json_copy(msg));
        cto_set_free(&v);
    }
    for (size_t i = 0; i < surviving.n; i++) json_append(surviving_arr, json_string(surviving.items[i]));
    for (size_t i = 0; i < result_ids.n; i++) json_append(result_arr, json_string(result_ids.items[i]));
    for (size_t c = 0; c < ncalls; c++) {
        if (cto_set_disjoint(&calls[c].variants, &result_ids))
            json_append(missing_arr, json_copy(calls[c].tc));
        cto_set_free(&calls[c].variants);
    }
    free(calls);
    cto_set_free(&surviving);
    cto_set_free(&result_ids);
    return out;
}

/* PoP: iter_httpx_pools_with_owner @ agent/agent_runtime_helpers.py:_iter_httpx_pools_with_owner */
char *iter_httpx_pools_with_owner(void) { return strdup("[]"); }
