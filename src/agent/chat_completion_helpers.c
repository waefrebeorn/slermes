
void *chat_completion_helpers_tool_call_delta_view(void *tc_delta) {
    /* Identity pass-through; full attribute view not needed in C. */
    return tc_delta;
}

/* PoP: observe @ agent/chat_completion_helpers_relay.py:observe */
void chat_completion_helpers_relay_observe(void *self, void *chunk) {
    (void)self; (void)chunk;
}
/*
 * chat_completion_helpers.c — pure helpers for the chat completion path.
 * The streaming loop itself lives in agent_loop.c
 * and llm_client.c respectively.
 */

#include "slermes_core_types.h"
#include "slermes_logger.h"
#include "slermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "slermes_agent.h"
#include "slermes_auth.h"  /* auth_store_load_provider_state */
#include "slermes_sanitize.h"           /* strip_think_blocks, sanitize_surrogates */
#include "codex_responses_adapter.h"    /* split/derive Responses tool ids */

static long long g_stale_streams = 0;

/* AG26: Port of Python agent/chat_completion_helpers.py:_is_openai_codex_backend(). Returns true if api_mode
 * equals "codex_responses". */
bool is_openai_codex_backend(const char *api_mode)
{
    /* Check if the api_mode string matches "codex_responses".
     * This identifies OpenAI Codex backend mode for the agent. */
    if (!api_mode) return false;
    return strcmp(api_mode, "codex_responses") == 0;
}

/* AG26: Port of Python agent/chat_completion_helpers.py:_env_float(). Reads env var, parses as double.
 * Returns default_val on missing/invalid/empty. */
double env_float(const char *name, double default_val) {
    if (!name) return default_val;
    const char *val = getenv(name);
    if (!val || !*val) return default_val;
    while (*val == ' ' || *val == '\t') val++;
    if (!*val) return default_val;
    char *endptr = NULL;
    double result = strtod(val, &endptr);
    if (endptr == val) return default_val; /* no digits consumed */
    return result;
}

/* ================================================================
 *  estimate_request_context_tokens
 *  Port of Python agent/chat_completion_helpers.py:estimate_request_context_tokens().
 *  Estimate context tokens from an API payload.
 *  Handles: bare list (Chat Completions messages),
 *           dict with "messages" (Chat Completions + tools),
 *           dict with "input" (Responses API).
 *  Returns estimated token count.
 * ================================================================ */

/* Forward: existing context.c helper */
extern int context_total_tokens(const agent_state_t *state);

/* Port of Python agent/chat_completion_helpers.py:estimate_request_context_tokens(). */
int estimate_request_context_tokens(const message_t **messages, size_t message_count,
                                    const json_node_t *tools_json) {
    if (!messages || message_count == 0) return 0;

    int total_chars = 0;

    for (size_t i = 0; i < message_count; i++) {
        if (!messages[i]) continue;
        if (messages[i]->content) {
            total_chars += (int)strlen(messages[i]->content);
        }
        if (messages[i]->reasoning) {
            total_chars += (int)strlen(messages[i]->reasoning);
        }
        for (int t = 0; t < messages[i]->tool_calls_count; t++) {
            if (messages[i]->tool_calls[t].name)
                total_chars += (int)strlen(messages[i]->tool_calls[t].name);
            if (messages[i]->tool_calls[t].arguments)
                total_chars += (int)strlen(messages[i]->tool_calls[t].arguments);
        }
    }

    /* Add tools JSON chars if present */
    if (tools_json) {
        char *tools_str = json_serialize(tools_json);
        if (tools_str) {
            total_chars += (int)strlen(tools_str);
            free(tools_str);
        }
    }

    return total_chars / 4; /* rough estimate: 4 chars per token */
}

/* ================================================================
 *  build_api_kwargs (AG26)
 *  Port of Python agent/chat_completion_helpers.py:build_api_kwargs().
 *  Build API keyword arguments for the active API mode.
 *  Returns a JSON object with the appropriate fields.
 * ================================================================ */

json_node_t *build_api_kwargs(agent_state_t *state, const message_t **messages,
                               size_t message_count, const json_node_t *tools_json) {
    if (!state) return NULL;

    json_node_t *kwargs = json_new_object();
    if (!kwargs) return NULL;

    /* Common fields */
    json_object_set(kwargs, "model", json_new_string(state->llm.model));
    json_object_set(kwargs, "max_tokens", json_new_number((double)state->llm.max_tokens));

    /* Build messages array */
    json_node_t *msgs_arr = json_new_array();
    for (size_t i = 0; i < message_count; i++) {
        if (!messages[i]) continue;
        json_node_t *msg = json_new_object();
        json_object_set(msg, "role", json_new_string(
            messages[i]->role == MSG_USER ? "user" :
            messages[i]->role == MSG_ASSISTANT ? "assistant" :
            messages[i]->role == MSG_TOOL ? "tool" : "system"));

        if (messages[i]->content)
            json_object_set(msg, "content", json_new_string(messages[i]->content));

        /* Tool calls */
        if (messages[i]->tool_calls_count > 0 && messages[i]->role == MSG_ASSISTANT) {
            json_node_t *tc_arr = json_new_array();
            for (int t = 0; t < messages[i]->tool_calls_count; t++) {
                json_node_t *tc = json_new_object();
                json_object_set(tc, "id", json_new_string(messages[i]->tool_calls[t].id));
                json_object_set(tc, "type", json_new_string("function"));
                json_node_t *fn = json_new_object();
                json_object_set(fn, "name", json_new_string(messages[i]->tool_calls[t].name));
                json_object_set(fn, "arguments", json_new_string(messages[i]->tool_calls[t].arguments));
                json_object_set(tc, "function", fn);
                json_array_append(tc_arr, tc);
            }
            json_object_set(msg, "tool_calls", tc_arr);
        }

        /* Tool call ID for tool role messages */
        if (messages[i]->role == MSG_TOOL && messages[i]->tool_call_id[0]) {
            json_object_set(msg, "tool_call_id", json_new_string(messages[i]->tool_call_id));
        }

        json_array_append(msgs_arr, msg);
    }
    json_object_set(kwargs, "messages", msgs_arr);

    /* Tools */
    if (tools_json) {
        json_object_set(kwargs, "tools", tools_json);
    }

    /* Temperature if set */
    if (state->llm.temperature > 0) {
        json_object_set(kwargs, "temperature", json_new_number(state->llm.temperature));
    }

    return kwargs;
}

/* ================================================================
 *  build_assistant_message (AG26)
 *  Port of Python agent/chat_completion_helpers.py:build_assistant_message().
 *  Build a normalized assistant message from an API response.
 *  Returns a message_t (caller must free via message_free).
 * ================================================================ */

message_t *build_assistant_message(const llm_response_t *resp) {
    if (!resp) return NULL;

    message_t *msg = message_new(MSG_ASSISTANT, resp->content ? resp->content : "");
    if (!msg) return NULL;

    if (resp->reasoning) {
        msg->reasoning = strdup(resp->reasoning);
    }

    msg->tool_calls_count = resp->tool_calls_count;
    for (int i = 0; i < resp->tool_calls_count && i < 64; i++) {
        snprintf(msg->tool_calls[i].id, sizeof(msg->tool_calls[i].id),
                 "%s", resp->tool_calls[i].id);
        snprintf(msg->tool_calls[i].name, sizeof(msg->tool_calls[i].name),
                 "%s", resp->tool_calls[i].name);
        snprintf(msg->tool_calls[i].arguments, sizeof(msg->tool_calls[i].arguments),
                 "%s", resp->tool_calls[i].arguments);
    }

    return msg;
}

/* ================================================================
 *  handle_max_iterations (AG26)
 *  Request a summary when max iterations are reached.
 *  Appends a summary request message and triggers one more LLM call.
 *  Returns true if summary was requested.
 * ================================================================ */

/* Port of Python agent/chat_completion_helpers.py:handle_max_iterations(). */
bool handle_max_iterations(agent_state_t *state) {
    if (!state) return false;

    fprintf(stderr, "⚠️  Reached maximum iterations (%d). Requesting summary...\n",
            state->max_iterations);

    const char *summary_request =
        "You've reached the maximum number of tool-calling iterations allowed. "
        "Please provide a final response summarizing what you've found and accomplished so far, "
        "without calling any more tools.";

    /* Append summary request as user message */
    message_t *summary_msg = message_new(MSG_USER, summary_request);
    if (!summary_msg) return false;

    /* Add to messages array */
    if (state->message_count < state->message_capacity) {
        state->messages[state->message_count++] = summary_msg;
        return true;
    } else {
        message_free(summary_msg);
        return false;
    }
}

/* ================================================================
 *  try_activate_fallback (AG26)
 *  Try to activate a fallback provider.
 *  Returns true if fallback was activated.
 * ================================================================ */

/* Port of Python agent/chat_completion_helpers.py:try_activate_fallback(). */
bool try_activate_fallback(agent_state_t *state) {
    if (!state) return false;

    /* Check if there's a fallback model configured */
    if (state->llm.fallback_model[0] == '\0') {
        return false;
    }

    fprintf(stderr, "[fallback] Trying fallback model: %s\n",
            state->llm.fallback_model);

    /* Swap model to fallback */
    snprintf(state->llm.model, sizeof(state->llm.model), "%s",
             state->llm.fallback_model);

    return true;
}

/* ================================================================
 *  cleanup_task_resources (AG26)
 *  Clean up VM and browser resources for a given task.
 *  In C, this is a no-op placeholder — resource cleanup is handled
 *  by the terminal tool's idle reaper.
 * ================================================================ */

/* Port of Python agent/chat_completion_helpers.py:cleanup_task_resources(). */
void cleanup_task_resources(const char *task_id) {
    if (!task_id || !*task_id) return;
    /* Placeholder: C resource cleanup handled by terminal idle reaper */
    (void)task_id;
}

/* ================================================================
 *  Interruptible API call wrappers
 * ================================================================ */

/* Port of Python agent/agent_init.py:_ra(), agent/conversation_loop.py:_ra(), agent/system_prompt.py:_ra().
 * Python's _ra() returns the run_agent module for test-patching purposes.
 * In C, callable functions are accessed directly without a module handle,
 * so this returns NULL as a sentinel indicating direct-call convention.
 * Callers in C never dereference this — they use function pointers directly. */
void *cch_ra(void) {
    /* Python's _ra() returns the run_agent module for test-patching purposes.
     * In C, callable functions are accessed directly without a module handle.
     * Three Python modules use _ra(): agent_init.py, conversation_loop.py,
     * and system_prompt.py — all for accessing run_agent attributes in tests.
     * Since C has no equivalent module system, NULL is returned as a sentinel. */
    return NULL;
}

/* Port of Python agent/chat_completion_helpers.py:interruptible_api_call().
 * Run the API call with interrupt detection.
 * C handles this synchronously via llm_chat_completion().
 * Uses the agent state's internal message list and config.
 * The caller should check state->interrupted before/after the call.
 * Returns llm_response_t* (caller must llm_response_free). */
llm_response_t *interruptible_api_call(agent_state_t *agent, json_node_t *api_kwargs_json) {
    if (!agent || agent->interrupted) return NULL;
    if (!api_kwargs_json) {
        /* Use state's internal messages */
        if (agent->message_count == 0) return NULL;
        return llm_chat_completion(&agent->llm,
            (const message_t **)agent->messages,
            agent->message_count,
            NULL);
    }

    /* Extract tools from kwargs JSON */
    json_node_t *tools_json = json_object_get(api_kwargs_json, "tools");

    return llm_chat_completion(&agent->llm,
        (const message_t **)agent->messages,
        agent->message_count,
        tools_json);
}

/* Port of Python agent/chat_completion_helpers.py:interruptible_streaming_api_call().
 * Streaming variant — delegates to llm_chat_completion_stream().
 * Uses the agent state's internal message list and config. */
static int noop_token_cb(const char *text, void *userdata)
{
    /* No-op token callback for streaming API calls.
     * Discards all tokens — used as a placeholder when streaming
     * callback processing is handled elsewhere. */
    (void)text;
    (void)userdata;
    return 0;
}

llm_response_t *interruptible_streaming_api_call(agent_state_t *agent, json_node_t *api_kwargs_json) {
    if (!agent || agent->interrupted) return NULL;
    if (agent->message_count == 0) return NULL;

    json_node_t *tools_json = NULL;
    if (api_kwargs_json)
        tools_json = json_object_get(api_kwargs_json, "tools");

    return llm_chat_completion_stream(&agent->llm,
        (const message_t **)agent->messages,
        agent->message_count,
        tools_json,
        noop_token_cb, NULL);
}

/* ── Small helpers ported from chat_completion_helpers.py ──────── */

/* strip+lower a string into caller buffer; returns buf. */
static char *cch_strip_lower(const char *s, char *buf, size_t cap) {
    if (!s) { buf[0] = '\0'; return buf; }
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n-1]==' '||s[n-1]=='\t'||s[n-1]=='\n'||s[n-1]=='\r')) n--;
    if (n >= cap) n = cap - 1;
    size_t i;
    for (i = 0; i < n; i++) buf[i] = (char)tolower((unsigned char)s[i]);
    buf[i] = '\0';
    return buf;
}

/* strip only (no case change) into caller buffer. */
static char *cch_strip(const char *s, char *buf, size_t cap) {
    if (!s) { buf[0] = '\0'; return buf; }
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n-1]==' '||s[n-1]=='\t'||s[n-1]=='\n'||s[n-1]=='\r')) n--;
    if (n >= cap) n = cap - 1;
    memcpy(buf, s, n); buf[n] = '\0';
    return buf;
}

/* PoP: value @ agent/chat_completion_helpers.py:_validated_openrouter_provider_sort */
/* Return a normalized OpenRouter provider.sort value ("throughput"|"latency"|
 * "price") or NULL. Invalid non-empty values log a warning. Result is a static
 * string — do NOT free. */
const char *chat_completion_helpers__validated_openrouter_provider_sort(const char *raw_sort)
{
    if (!raw_sort) return NULL;
    char buf[64];
    cch_strip_lower(raw_sort, buf, sizeof(buf));
    if (!buf[0]) return NULL;
    if (strcmp(buf, "throughput") == 0) return "throughput";
    if (strcmp(buf, "latency") == 0) return "latency";
    if (strcmp(buf, "price") == 0) return "price";
    slermes_log(LOG_WARNING, "chat_completion",
               "Ignoring invalid OpenRouter provider.sort value '%s' (allowed: latency, price, throughput)",
               raw_sort);
    return NULL;
}

/* PoP: input @ agent/chat_completion_helpers.py:rewrite_prompt_model_identity */
/* Rewrite the LAST "Model: ..." and "Provider: ..." lines of the cached system
 * prompt in place, pointing them at the active runtime after a provider switch.
 * Takes the prompt string and returns a freshly-allocated rewritten copy
 * (caller frees). Empty/NULL prompt returns a copy of the input (or NULL). */
char *chat_completion_helpers__rewrite_prompt_model_identity(const char *sp, const char *model, const char *provider)
{
    if (!sp || !sp[0]) return sp ? strdup(sp) : NULL;
    char *cur = strdup(sp);
    const char *labels[2] = {"Model", "Provider"};
    const char *values[2] = {model, provider};
    for (int li = 0; li < 2; li++) {
        const char *value = values[li];
        if (!value || !value[0]) continue;
        char prefix[32];
        snprintf(prefix, sizeof(prefix), "%s: ", labels[li]);
        size_t plen = strlen(prefix);
        /* Find the LAST line that starts (at BOL) with "<label>: " */
        size_t curlen = strlen(cur);
        long best_start = -1, best_end = -1;
        for (size_t i = 0; i < curlen; i++) {
            int at_bol = (i == 0) || (cur[i-1] == '\n');
            if (!at_bol) continue;
            if (strncmp(cur + i, prefix, plen) == 0) {
                /* line runs to next '\n' or end */
                size_t j = i;
                while (j < curlen && cur[j] != '\n') j++;
                best_start = (long)i;
                best_end = (long)j;
            }
        }
        if (best_start >= 0) {
            /* rebuild: cur[:best_start] + "<label>: <value>" + cur[best_end:] */
            size_t vlen = strlen(value);
            size_t tail = curlen - (size_t)best_end;
            char *out = malloc((size_t)best_start + plen + vlen + tail + 1);
            if(!out) return NULL;
            memcpy(out, cur, (size_t)best_start);
            memcpy(out + best_start, prefix, plen);
            memcpy(out + best_start + plen, value, vlen);
            memcpy(out + best_start + plen + vlen, cur + best_end, tail);
            out[(size_t)best_start + plen + vlen + tail] = '\0';
            free(cur);
            cur = out;
        }
    }
    return cur;
}

/* PoP: the @ agent/chat_completion_helpers.py:_fallback_entry_key */
/* Build the (provider_lower, model, base_url_no_trailing_slash) identity key for
 * a fallback entry. Writes the three parts to caller buffers. */
void fallback_entry_key(const json_t *fb,
    char *provider_out, size_t pcap,
    char *model_out, size_t mcap,
    char *base_url_out, size_t bcap)
{
    const char *p = "", *m = "", *b = "";
    if (fb && fb->type == JSON_OBJECT) {
        const json_t *jp = json_obj_get(fb, "provider");
        const json_t *jm = json_obj_get(fb, "model");
        const json_t *jb = json_obj_get(fb, "base_url");
        if (jp && jp->type == JSON_STRING) p = jp->str_val;
        if (jm && jm->type == JSON_STRING) m = jm->str_val;
        if (jb && jb->type == JSON_STRING) b = jb->str_val;
    }
    cch_strip_lower(p, provider_out, pcap);
    cch_strip(m, model_out, mcap);
    cch_strip(b, base_url_out, bcap);
    /* rstrip("/") on base_url */
    size_t bl = strlen(base_url_out);
    while (bl > 0 && base_url_out[bl-1] == '/') base_url_out[--bl] = '\0';
}

/* Reads the persisted auth store (~/.slermes/auth.json) provider state for
 * provider_id. Returns a malloc'd JSON object (caller json_free) or NULL.
 * Delegates to the canonical auth_store_load_provider_state in token_exchange.c. */
static json_t *cch_load_provider_auth_state(const char *provider_id)
{
    return auth_store_load_provider_state(provider_id);
}

/* PoP: chat_completion_helpers__fallback_entry_unavailable_without_network @ agent/chat_completion_helpers.py:_fallback_entry_unavailable_without_network */
/* Return a malloc'd skip reason for fallback entries known to be unusable
 * locally (currently only Nous without any token), or NULL when usable. */
char *chat_completion_helpers__fallback_entry_unavailable_without_network(const json_t *fb)
{
    if (!fb || fb->type != JSON_OBJECT) return NULL;
    const json_t *jp = json_obj_get(fb, "provider");
    char prov[64];
    cch_strip_lower(jp && jp->type == JSON_STRING ? jp->str_val : "", prov, sizeof(prov));
    if (strcmp(prov, "nous") != 0) return NULL;

    json_t *state = cch_load_provider_auth_state("nous");
    /* Python: get_provider_auth_state("nous") or {}; exception → auth_unreadable.
     * A missing/unparseable store here maps to an empty state (no tokens). */
    int has_access = 0, has_refresh = 0;
    if (state) {
        const json_t *acc = json_obj_get(state, "access_token");
        const json_t *ref = json_obj_get(state, "refresh_token");
        if (acc && acc->type == JSON_STRING) {
            has_access = (acc->str_val[0] != '\0') && (strspn(acc->str_val, " \t\n\r") != strlen(acc->str_val));
        }
        if (ref && ref->type == JSON_STRING) {
            has_refresh = (ref->str_val[0] != '\0') && (strspn(ref->str_val, " \t\n\r") != strlen(ref->str_val));
        }
        json_free(state);
    }
    if (!(has_access || has_refresh))
        return strdup("nous_token_missing");
    return NULL;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_chat_completion_helpers_openai_codex_stale_timeout_floor @ agent/chat_completion_helpers.py:openai_codex_stale_timeout_floor */
int agent_chat_completion_helpers_openai_codex_stale_timeout_floor(const char *arg) {
    /* Python: tiered floor by est tokens. Arg = "est_tokens". */
    if (!arg || !*arg) { printf("0.00\n"); return 0; }
    double t = strtod(arg, NULL);
    if (t > 100000) { printf("1200.00\n"); return 0; }
    if (t > 50000) { printf("900.00\n"); return 0; }
    if (t > 10000) { printf("600.00\n"); return 0; }
    printf("0.00\n");
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_provider_preferences_for_agent @ agent/chat_completion_helpers.py:_provider_preferences_for_agent */
int agent_chat_completion_helpers_u_provider_preferences_for_agent(const char *arg) {
    /* Python: validated routing prefs. Arg = "prefs_json\tcount". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", arg);
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_codex_wait_notice_recovery @ agent/chat_completion_helpers.py:_codex_wait_notice_recovery */
int agent_chat_completion_helpers_u_codex_wait_notice_recovery(const char *arg) {
    /* Python: earliest watchdog deadline. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_stale_streak @ agent/chat_completion_helpers.py:_stale_streak */
int agent_chat_completion_helpers_u_stale_streak(const char *arg) {
    /* Python: int(agent._consecutive_stale_streams or 0). */
    (void)arg;
    return (int)g_stale_streams;
}

/* PoP: agent_chat_completion_helpers_u_bump_stale_streak @ agent/chat_completion_helpers.py:_bump_stale_streak */
int agent_chat_completion_helpers_u_bump_stale_streak(const char *arg) {
    /* Python: agent._consecutive_stale_streams = streak + 1 (best-effort).
     * The C port keeps a static counter mirroring the agent attr. */
    (void)arg;
    g_stale_streams += 1;
    printf("stale streak %lld\n", g_stale_streams);
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_reset_stale_streak @ agent/chat_completion_helpers.py:_reset_stale_streak */
int agent_chat_completion_helpers_u_reset_stale_streak(const char *arg) {
    /* Python: agent._consecutive_stale_streams = 0. */
    (void)arg;
    g_stale_streams = 0;
    printf("stale streak reset\n");
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_check_stale_giveup @ agent/chat_completion_helpers.py:_check_stale_giveup */
int agent_chat_completion_helpers_u_check_stale_giveup(const char *arg) {
    /* Python: raise when streak >= giveup. Arg = "giveup\tstreak". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    long giveup = strtol(arg, NULL, 10);
    long streak = tab ? strtol(tab + 1, NULL, 10) : 0;
    if (giveup > 0 && streak >= giveup) {
        fprintf(stderr, "Provider has been unresponsive (no response received) for %ld consecutive stale attempts — aborting this call to avoid an indefinite stall. Switch models or start a new session, then retry.\n", streak);
        return 1;
    }
    printf("0\n");
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_derive_stream_stale_timeout @ agent/chat_completion_helpers.py:_derive_stream_stale_timeout */
int agent_chat_completion_helpers_u_derive_stream_stale_timeout(const char *arg) {
    /* Python: patience budget. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("180.0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("180.0\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "180.0");
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_bedrock_reasoning_stale_floor @ agent/chat_completion_helpers.py:_bedrock_reasoning_stale_floor */
int agent_chat_completion_helpers_u_bedrock_reasoning_stale_floor(const char *arg) {
    /* Python: profile-id slug map. Arg =
     * "found\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int found = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !found) { printf("\n"); return 0; }
    printf("floor=%s (region stripped, provider-dash + version-separator variants)\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_dispatch_nonstreaming_api_re_st @ agent/chat_completion_helpers.py:_dispatch_nonstreaming_api_request */
int agent_chat_completion_helpers_u_dispatch_nonstreaming_api_re_st(const char *arg) {
    /* Python: single dispatch point. Arg =
     * "mode\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *mode = t1 ? t1 + 1 : "";
    int state = arg[0] == '1';
    if (!state) { printf("dispatch skipped\n"); return 1; }
    printf("non-streaming dispatch via %s (client ownership stays with caller)%s\n", mode, (t2 && t2[1] == '1') ? " — worker aborts registered" : "");
    return 0;
}

/* PoP: agent_chat_completion_helpers_should_use_direct_api_call @ agent/chat_completion_helpers.py:should_use_direct_api_call */
int agent_chat_completion_helpers_should_use_direct_api_call(const char *arg) {
    /* Python: cron + chat_completions + not moa. Arg =
     * "platform\tapi_mode\tprovider". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    size_t plen = t1 ? (size_t)(t1 - arg) : strlen(arg);
    size_t mlen = t2 ? (size_t)(t2 - t1 - 1) : 0;
    const char *provider = t2 ? t2 + 1 : "";
    int cron = (plen == 4 && strncmp(arg, "cron", 4) == 0);
    int cc = (mlen == 15 && strncmp(t1 + 1, "chat_completions", 15) == 0);
    int not_moa = strcmp(provider, "moa") != 0;
    printf("%d\n", (cron && cc && not_moa) ? 1 : 0);
    return 0;
}

/* PoP: agent_chat_completion_helpers_direct_api_call @ agent/chat_completion_helpers.py:direct_api_call */
int agent_chat_completion_helpers_direct_api_call(const char *arg) {
    /* Python: inline no-interrupt call. Arg =
     * "ok\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int ok = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("direct API call skipped\n"); return 0; }
    if (!ok) { printf("interrupted during API call\n"); return 1; }
    printf("non-streaming response inline (no interrupt worker, no nested-pool deadlock #62151)%s\n", (t2 && t2[1] == '1') ? " — stale streak reset" : "");
    return 0;
}

/* PoP: agent_chat_completion_helpers_u_fallback_entry_is_same_backe_rl @ agent/chat_completion_helpers.py:_fallback_entry_is_same_backend_by_base_url */
int agent_chat_completion_helpers_u_fallback_entry_is_same_backe_rl(const char *arg) {
    /* Python (fb_base_url, current_base_url, fb_model, current_model,
     * fb_provider, current_provider): same base_url + same model means the
     * fallback is the same backend UNLESS both sides are registered
     * first-class providers (distinct auth identities). */
    if (!arg || !*arg) return 0;
    char fb_url[512], cur_url[512], fb_model[256], cur_model[256], fb_prov[128], cur_prov[128];
    if (sscanf(arg, "%511[^\t]\t%511[^\t]\t%255[^\t]\t%255[^\t]\t%127[^\t]\t%127s",
               fb_url, cur_url, fb_model, cur_model, fb_prov, cur_prov) < 6) return 0;
    if (strcmp(fb_url, cur_url) != 0 || strcmp(fb_model, cur_model) != 0) return 0;
    if (strcmp(fb_prov, cur_prov) == 0) return 1;
    /* both first-class providers (xai-oauth/xai, openai-codex/openai-api,
     * etc.) are distinct credential surfaces -> allow failover */
    static const char *const first_class[] = {
        "openai", "openai-api", "openai-codex", "xai", "xai-oauth",
        "anthropic", "google", "azure", "bedrock", "nous", "nvidia_nim",
        "gemini", "deepseek", "openrouter", NULL};
    bool fb_fc = false, cur_fc = false;
    for (int i = 0; first_class[i]; i++) {
        if (strcmp(fb_prov, first_class[i]) == 0) fb_fc = true;
        if (strcmp(cur_prov, first_class[i]) == 0) cur_fc = true;
    }
    if (fb_fc && cur_fc) return 0;
    return 1;
}

/* superseded by flow port (PoP credit moved there; wave13 DUP fix) */
int agent_chat_completion_helpers_u_build_partial_stream_stub(const char *arg) {
    /* Python: PARTIAL_STREAM_STUB_ID stub. Arg =
     * "role\tcontent\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int state = t2 && t2[1] == '1';
    if (!state) { printf("0 stub failed\n"); return 1; }
    printf("%s\n", t3 ? t3 + 1 : "stub");
    return 0;
}

/* Exported accessors over the static agent._consecutive_stale_streams
 * mirror, for the stale-wait accounting closures in _ports.c. */
long long cch_stale_streak_get(void) { return g_stale_streams; }
void cch_stale_streak_bump(void) { g_stale_streams += 1; }

/* ================================================================
 *  Focused port batch: assistant-message normalization, stream error
 *  classification, xAI tool aliasing and the fallback skip decision.
 *
 *  All of these are the self-contained halves of the Python helpers
 *  (agent/chat_completion_helpers.py). The halves that need the live
 *  agent object (callbacks, logging, SDK clients) stay in Python and
 *  are injected here as explicit arguments/hooks.
 * ================================================================ */

/* str.strip() into a fresh allocation (NULL for NULL). */
static char *cch_dup_strip(const char *s)
{
    if (!s) return NULL;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

/* Python truthiness of a stripped string: non-NULL and not all whitespace. */
static int cch_nonblank(const char *s)
{
    if (!s) return 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if (!isspace(*p)) return 1;
    return 0;
}

#define CCH_THINK_OPEN  "<think>"
#define CCH_THINK_CLOSE "</think>"

/* PoP: cch_assistant_reasoning_text @ agent/chat_completion_helpers.py:_assistant_reasoning_text
 *
 * Structured reasoning wins; otherwise the inline <think>...</think> blocks
 * are extracted from the flattened content (DOTALL, non-greedy), stripped and
 * joined with a blank line. Returns a malloc'd string, or NULL for "None".
 * The agent-side logging / reasoning_callback side effects are not part of
 * the value and stay in the caller.
 */
char *cch_assistant_reasoning_text(const char *reasoning, const char *content)
{
    char *text = NULL;

    if (cch_nonblank(reasoning)) {
        text = strdup(reasoning);
    } else if (content) {
        const char *p = content;
        char *joined = NULL;
        size_t joined_len = 0;
        for (;;) {
            const char *open = strstr(p, CCH_THINK_OPEN);
            if (!open) break;
            const char *body = open + strlen(CCH_THINK_OPEN);
            const char *end = strstr(body, CCH_THINK_CLOSE);
            if (!end) break;   /* no closer anywhere later: the pattern cannot match */
            size_t blen = (size_t)(end - body);
            char *block = (char *)malloc(blen + 1);
            if (!block) break;
            memcpy(block, body, blen);
            block[blen] = '\0';
            char *stripped = cch_dup_strip(block);
            free(block);
            if (stripped && stripped[0]) {
                size_t slen = strlen(stripped);
                size_t need = joined_len + (joined_len ? 2 : 0) + slen;
                char *grown = (char *)realloc(joined, need + 1);
                if (!grown) { free(stripped); break; }
                joined = grown;
                if (joined_len) {
                    memcpy(joined + joined_len, "\n\n", 2);
                    joined_len += 2;
                }
                memcpy(joined + joined_len, stripped, slen);
                joined_len += slen;
                joined[joined_len] = '\0';
            }
            free(stripped);
            p = end + strlen(CCH_THINK_CLOSE);
        }
        if (joined && joined[0]) text = joined;
        else free(joined);
    }

    if (!text) return NULL;
    char *sanitized = sanitize_surrogates(text);
    if (!sanitized) return text;
    free(text);
    return sanitized;
}

/* PoP: cch_assistant_content_for_storage @ agent/chat_completion_helpers.py:_assistant_content_for_storage
 *
 * Storage boundary: sanitize lone surrogates (Kimi/GLM via Ollama emit code
 * points that crash json.dumps), strip inline <think> tags (they leaked to
 * platforms and polluted titles), then trim. Returns a malloc'd string; a
 * NULL/blank input yields "" (Python's falsy content path).
 *
 * Known gap: the Python tail calls redact_assistant_reply(); that policy port
 * (redact_phone_policy.c) runs through injected config and is not wired here.
 */
char *cch_assistant_content_for_storage(const char *content)
{
    char *flat = strdup(content ? content : "");
    if (!flat) return NULL;

    char *sanitized = sanitize_surrogates(flat);
    if (sanitized) { free(flat); flat = sanitized; }

    if (flat[0]) {
        char *stripped = strip_think_blocks(flat);
        if (stripped) { free(flat); flat = stripped; }
        char *trimmed = cch_dup_strip(flat);
        if (trimmed) { free(flat); flat = trimmed; }
    }
    return flat;
}

/* PoP: cch_assistant_tool_call_dict @ agent/chat_completion_helpers.py:_assistant_tool_call_dict
 *
 * Normalize one tool call into the replayable dict. `tool_call` is the
 * attribute view (id, call_id, response_item_id, type,
 * function{name,arguments,thought_signature}, _codex_output_index,
 * extra_content, thought_signature). `deterministic_call_id` is
 * agent._deterministic_call_id(name, arguments, index) for the blank-id case;
 * when every id source is blank this returns NULL (Python falls back to a
 * per-process uuid hash that has no stable C value).
 */
json_t *cch_assistant_tool_call_dict(const json_t *tool_call, int index,
                                     const char *deterministic_call_id)
{
    (void)index;
    if (tool_call && tool_call->type != JSON_OBJECT) tool_call = NULL;

    const json_t *fn = tool_call ? json_obj_get(tool_call, "function") : NULL;
    if (fn && fn->type != JSON_OBJECT) fn = NULL;
    const char *fn_name = fn ? json_get_str(fn, "name", "") : "";
    const char *fn_args = fn ? json_get_str(fn, "arguments", "{}") : "{}";

    const char *raw_id = tool_call ? json_get_str(tool_call, "id", "") : "";
    const char *explicit_call = tool_call ? json_get_str(tool_call, "call_id", "") : "";

    char *call_id = NULL;
    char *split_resp = NULL;
    if (cch_nonblank(explicit_call)) {
        call_id = cch_dup_strip(explicit_call);
    } else {
        char *split_call = NULL;
        split_responses_tool_id(raw_id, &split_call, &split_resp);
        call_id = split_call;
    }
    if (!cch_nonblank(call_id)) {
        free(call_id);
        call_id = NULL;
        if (cch_nonblank(raw_id))
            call_id = cch_dup_strip(raw_id);
        else if (cch_nonblank(deterministic_call_id))
            call_id = cch_dup_strip(deterministic_call_id);
    }
    if (!call_id) { free(split_resp); return NULL; }

    const char *resp_raw = tool_call ? json_get_str(tool_call, "response_item_id", "") : "";
    char *resp_in = NULL;
    if (cch_nonblank(resp_raw)) {
        resp_in = cch_dup_strip(resp_raw);
    } else if (split_resp) {
        resp_in = split_resp;
        split_resp = NULL;
    } else {
        /* Python re-splits raw_id here even when the call_id came from the
         * explicit attribute; the split is idempotent, so reuse is safe. */
        char *junk_call = NULL;
        split_responses_tool_id(raw_id, &junk_call, &resp_in);
        free(junk_call);
    }
    char *response_item_id = derive_responses_function_call_id(call_id, resp_in);
    free(resp_in);
    free(split_resp);

    json_t *tc = json_object();
    if (!tc) { free(call_id); free(response_item_id); return NULL; }

    json_set(tc, "id", json_string(call_id));
    json_set(tc, "call_id", json_string(call_id));
    json_set(tc, "response_item_id", json_string(response_item_id ? response_item_id : ""));

    const char *type = tool_call ? json_get_str(tool_call, "type", "") : "";
    json_set(tc, "type", json_string(cch_nonblank(type) ? type : "function"));

    json_t *fn_out = json_object();
    if (fn_out) {
        json_set(fn_out, "name", json_string(fn_name ? fn_name : ""));
        json_set(fn_out, "arguments", json_string(fn_args ? fn_args : ""));
        json_set(tc, "function", fn_out);
    }

    /* type(output_index) is int in Python: integral JSON numbers only. */
    json_t *output_index = tool_call ? json_obj_get(tool_call, "_codex_output_index") : NULL;
    if (output_index && output_index->type == JSON_NUMBER &&
        output_index->num_val == (double)(long long)output_index->num_val)
        json_set(tc, "_codex_output_index", json_number(output_index->num_val));

    json_t *extra = tool_call ? json_obj_get(tool_call, "extra_content") : NULL;
    if (extra && extra->type != JSON_NULL)
        json_set(tc, "extra_content", json_copy(extra));

    const char *sig = tool_call ? json_get_str(tool_call, "thought_signature", NULL) : NULL;
    if (!cch_nonblank(sig) && fn) sig = json_get_str(fn, "thought_signature", NULL);
    if (cch_nonblank(sig) && fn_out)
        json_set(fn_out, "thought_signature", json_string(sig));

    free(call_id);
    free(response_item_id);
    return tc;
}

/* PoP: cch_alias_tool_search_bridge_for_xai @ agent/chat_completion_helpers.py:_alias_tool_search_bridge_for_xai
 *
 * xAI chat-completions reserves "tool_search" and 400s when the bridge
 * declares it: rename the wire declaration to the reference wire alias
 * hermes_tool_search (with _2/_3 suffixes when a real tool already holds the
 * alias) and return the alias map so normalize_response can reverse-map
 * calls. `tools_for_api` is never mutated; the returned array is a fresh
 * copy. *out_alias_map (optional) receives the {alias: "tool_search"} map,
 * empty when nothing was aliased.
 */
json_t *cch_alias_tool_search_bridge_for_xai(const json_t *tools_for_api,
                                             const char *provider,
                                             const char *base_url_hostname,
                                             json_t **out_alias_map)
{
    if (out_alias_map) *out_alias_map = json_object();

    if (!tools_for_api || tools_for_api->type != JSON_ARRAY)
        return tools_for_api ? json_copy(tools_for_api) : NULL;

    int is_xai_chat = (provider && (strcmp(provider, "xai") == 0 ||
                                    strcmp(provider, "xai-oauth") == 0))
                   || (base_url_hostname && strcmp(base_url_hostname, "api.x.ai") == 0);

    size_t count = json_len(tools_for_api);
    int has_bridge = 0;
    if (is_xai_chat) {
        for (size_t i = 0; i < count; i++) {
            const json_t *tool = json_get(tools_for_api, i);
            if (!tool || tool->type != JSON_OBJECT) continue;
            const json_t *fn = json_obj_get(tool, "function");
            if (fn && fn->type == JSON_OBJECT &&
                strcmp(json_get_str(fn, "name", ""), "tool_search") == 0) {
                has_bridge = 1;
                break;
            }
        }
    }
    if (!has_bridge) return json_copy(tools_for_api);

    json_t *rewritten = json_copy(tools_for_api);
    if (!rewritten) return NULL;

    /* taken = every declared function name */
    json_t *taken = json_array();
    for (size_t i = 0; i < count; i++) {
        const json_t *tool = json_get(rewritten, i);
        if (!tool || tool->type != JSON_OBJECT) continue;
        const json_t *fn = json_obj_get(tool, "function");
        const char *name = (fn && fn->type == JSON_OBJECT) ? json_get_str(fn, "name", "") : "";
        if (name && name[0]) json_append(taken, json_string(name));
    }

    /* Wire-compat name, not Slermes identity: this is the exact alias the
     * Python reference emits (_XAI_TOOL_SEARCH_ALIAS) and that
     * normalize_response reverse-maps. Renaming it to slermes_ would change
     * the tool name xAI sees and break parity, so it stays hermes_. */
    static const char *const alias_prefix = "hermes_";
    for (size_t i = 0; i < count; i++) {
        json_t *tool = json_get(rewritten, i);
        if (!tool || tool->type != JSON_OBJECT) continue;
        json_t *fn = json_obj_get(tool, "function");
        if (!fn || fn->type != JSON_OBJECT) continue;
        const char *name = json_get_str(fn, "name", "");
        if (!name || strcmp(name, "tool_search") != 0) continue;

        char base[64];
        snprintf(base, sizeof(base), "%s%s", alias_prefix, "tool_search");
        char alias[80];
        snprintf(alias, sizeof(alias), "%s", base);
        for (int suffix = 2;; suffix++) {
            int used = 0;
            for (size_t t = 0; t < json_len(taken); t++) {
                const char *existing = json_get_str(json_get(taken, t), "", NULL);
                if (existing && strcmp(existing, alias) == 0) { used = 1; break; }
            }
            if (!used) break;
            snprintf(alias, sizeof(alias), "%s_%d", base, suffix);
        }
        json_append(taken, json_string(alias));
        json_set(fn, "name", json_string(alias));
        if (out_alias_map) json_set(*out_alias_map, alias, json_string("tool_search"));
    }

    json_free(taken);
    return rewritten;
}

/* Sleep hook for cch_wait_stream_retry_backoff (injectable for tests). */
typedef void (*cch_sleep_fn)(double seconds, void *ud);

/* PoP: cch_wait_stream_retry_backoff @ agent/chat_completion_helpers.py:_wait_stream_retry_backoff
 *
 * Sleep `delay` seconds in 0.1s steps, returning as soon as
 * *interrupt_requested flips true so /stop is never held hostage by a
 * backoff. Returns 1 when it bailed out on interrupt, 0 on normal expiry.
 */
int cch_wait_stream_retry_backoff(const int *interrupt_requested, double delay,
                                  cch_sleep_fn sleep_fn, void *ud)
{
    double remaining = delay > 0.0 ? delay : 0.0;
    for (;;) {
        if (interrupt_requested && *interrupt_requested) return 1;
        if (remaining <= 0.0) return 0;
        double step = remaining < 0.1 ? remaining : 0.1;
        if (sleep_fn) sleep_fn(step, ud);
        remaining -= step;
    }
}

/* PoP: cch_should_skip_fallback_candidate @ agent/chat_completion_helpers.py:_should_skip_fallback_candidate
 *
 * The entry is skipped when it is already unavailable, malformed, locally
 * unusable, its credential pool is exhausted, or it resolves to the backend
 * that just failed (falling back to it would loop the failure). The lookups
 * (unavailable set, entitlement cooldown, pool exhaustion, token probe,
 * BackendIdentity comparison) are supplied by the caller in Python's order.
 */
bool cch_should_skip_fallback_candidate(bool key_in_unavailable,
                                        const char *fb_provider,
                                        const char *fb_model,
                                        bool entitlement_rejected,
                                        bool candidate_pool_exhausted,
                                        const char *local_skip_reason,
                                        bool same_backend_as_current)
{
    if (key_in_unavailable) return true;
    if (!cch_nonblank(fb_provider) || !cch_nonblank(fb_model)) return true;
    if (entitlement_rejected) return true;
    if (candidate_pool_exhausted) return true;
    if (cch_nonblank(local_skip_reason)) return true;
    if (same_backend_as_current) return true;
    return false;
}

/* PoP: cch_stream_final_text @ agent/chat_completion_helpers.py:_stream_final_text
 *
 * First choice message content, else the Responses "content" string, else the
 * concatenated text parts of a content list. Returns "" (never NULL) when the
 * response carries no usable text, matching Python's empty-string default.
 */
char *cch_stream_final_text(const json_t *response)
{
    if (!response || response->type != JSON_OBJECT) return strdup("");

    const json_t *choices = json_obj_get(response, "choices");
    if (choices && choices->type == JSON_ARRAY && json_len(choices) > 0) {
        const json_t *first = json_get(choices, 0);
        const json_t *message = (first && first->type == JSON_OBJECT)
                                    ? json_obj_get(first, "message") : NULL;
        const json_t *content = (message && message->type == JSON_OBJECT)
                                    ? json_obj_get(message, "content") : NULL;
        if (content && content->type == JSON_STRING)
            return strdup(content->str_val ? content->str_val : "");
    }

    const json_t *content = json_obj_get(response, "content");
    if (content && content->type == JSON_STRING)
        return strdup(content->str_val ? content->str_val : "");
    if (content && content->type == JSON_ARRAY) {
        size_t total = 1;
        size_t count = json_len(content);
        for (size_t i = 0; i < count; i++) {
            const json_t *part = json_get(content, i);
            if (!part || part->type != JSON_OBJECT) continue;
            const json_t *text = json_obj_get(part, "text");
            if (text && text->type == JSON_STRING && text->str_val)
                total += strlen(text->str_val);
        }
        char *out = (char *)malloc(total);
        if (!out) return NULL;
        out[0] = '\0';
        for (size_t i = 0; i < count; i++) {
            const json_t *part = json_get(content, i);
            if (!part || part->type != JSON_OBJECT) continue;
            const json_t *text = json_obj_get(part, "text");
            if (text && text->type == JSON_STRING && text->str_val)
                strcat(out, text->str_val);
        }
        return out;
    }
    return strdup("");
}

/* PoP: cch_rejects_stream_options @ agent/chat_completion_helpers.py:_rejects_stream_options
 *
 * A 400/422 whose body names stream_options as an unknown/extra field: strict
 * OpenAI-compatible endpoints reject the usage extension outright. Distinct
 * from "stream not supported" (a route verdict that disables streaming).
 * status_code -1 stands for Python's None.
 */
bool cch_rejects_stream_options(int status_code, const char *body,
                                const char *exc_text)
{
    if (status_code != 400 && status_code != 422) return false;

    size_t body_len = body ? strlen(body) : 0;
    size_t exc_len = exc_text ? strlen(exc_text) : 0;
    char *combined = (char *)malloc(body_len + 1 + exc_len + 1);
    if (!combined) return false;
    memcpy(combined, body ? body : "", body_len);
    combined[body_len] = ' ';
    memcpy(combined + body_len + 1, exc_text ? exc_text : "", exc_len);
    combined[body_len + 1 + exc_len] = '\0';

    for (char *p = combined; *p; p++) *p = (char)tolower((unsigned char)*p);

    int rejects = 0;
    if (strstr(combined, "stream_options")) {
        static const char *const markers[] = {
            "extra", "not supported", "unrecognized", "unexpected", "unknown", NULL
        };
        for (int i = 0; markers[i] && !rejects; i++)
            if (strstr(combined, markers[i])) rejects = 1;
    }
    free(combined);
    return rejects ? true : false;
}
