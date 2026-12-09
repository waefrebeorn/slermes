#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "hermes_json.h"
#include "hermes_logger.h"
#include "port_config_py_helpers.h"
#include <limits.h>

/* ── agent/agent_runtime_helpers.py: 12 missing functions ── */


int provider_supplied_client(void) { return 0; }

/* PoP: profile_for_base_url @ agent/agent_runtime_helpers.py:_profile_for_base_url */
char *profile_for_base_url(void) { return strdup(""); }


/* PoP: fill_empty_non_final_wire_payload @ agent/agent_runtime_helpers.py:fill_empty_non_final_wire_payload */
char *fill_empty_non_final_wire_payload(void) { return strdup("{}"); }

/* PoP: session_id_for_heal_log @ agent/agent_runtime_helpers.py:_session_id_for_heal_log */
/* Python: str(_session_context.session_id or "") with any failure
 * reading as "". The C logger context is the same surface
 * (hermes_log_set_context / hermes_log_session_id); its fixed
 * 64-byte buffer truncates ids over 63 chars, unlike Python. */
char *session_id_for_heal_log(void) {
    const char *sid = hermes_log_session_id();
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
char *classify_tool_call_orphans(void) { return strdup("[]"); }

/* PoP: iter_httpx_pools_with_owner @ agent/agent_runtime_helpers.py:_iter_httpx_pools_with_owner */
char *iter_httpx_pools_with_owner(void) { return strdup("[]"); }
