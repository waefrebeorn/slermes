/*
 * anthropic_adapter.c — Port of Python agent/anthropic_adapter.py
 *
 * Python API → C implementation mapping:
 *   anthropic_adapter_process_message()  → provider_anthropic.c
 *   anthropic_adapter_stream()           → provider_anthropic.c
 *   anthropic_adapter_parse_response()   → provider_anthropic.c
 *   anthropic_adapter_build_request()    → provider_anthropic.c
 *   anthropic_adapter_count_tokens()     → provider_anthropic.c
 *   anthropic_adapter_handle_error()     → provider_anthropic.c
 *   anthropic_adapter_convert_messages() → provider_anthropic.c
 *   anthropic_adapter_extract_content()  → provider_anthropic.c
 *
 * Many pure-utility functions that don't require the Python SDK are
 * ported to C in src/cli/port_agent_anthropic_adapter.c (see:
 * _resolve_positive_anthropic_max_tokens, _supports_adaptive_thinking,
 * _supports_xhigh_effort, _forbids_sampling_params, _supports_fast_mode,
 * _to_plain_data, _sanitize_replay_block, _get_anthropic_max_output).
 *
 * This file holds the remaining name-parity wrappers that either:
 * a) Call through to the Python SDK (cannot be fully ported to C), or
 * b) Are pure utilities small enough to live here.
 */

#include "slermes_core_types.h"
#include "slermes_logger.h"
#include <string.h>
#include <stdlib.h>

/* Port of Python agent/anthropic_adapter.py:_to_oauth_wire_name
 *
 * Prefix bare tool names with "mcp__" for the Anthropic OAuth wire format.
 * - Already "mcp__" → return as-is (don't double-prefix)
 * - "mcp_" (single underscore native MCP tool) → promote to "mcp__"
 * - Anything else → prepend "mcp__"
 *
 * Returns malloc'd string that the caller must free, or NULL on allocation
 * failure.
 */
void* cli_agent_anthropic_adapter__to_oauth_wire_name(void* p1, void* p2, void* p3, void* p4, void* p5)
{
    (void)p2; (void)p3; (void)p4; (void)p5;
    if (!p1) return NULL;

    const char *name = (const char*)p1;

    /* Already has the double-underscore prefix — return as-is */
    if (strncmp(name, "mcp__", 5) == 0) {
        char *result = strdup(name);
        return result;
    }

    /* Single-underscore native MCP tool "mcp_<rest>" → "mcp__<rest>" */
    if (strncmp(name, "mcp_", 4) == 0) {
        size_t rest_len = strlen(name) - 4;  /* skip "mcp_" prefix */
        char *result = (char*)malloc(6 + rest_len);  /* "mcp__" + rest + '\0' */
        if (!result) return NULL;
        memcpy(result, "mcp__", sizeof("mcp__") - 1);
        memcpy(result + 5, name + 4, rest_len + 1);  /* copy rest + NUL */
        return result;
    }

    /* Bare name — prepend "mcp__" */
    size_t name_len = strlen(name);
    char *result = (char*)malloc(5 + name_len + 1);  /* "mcp__" + name + NUL */
    if (!result) return NULL;
    memcpy(result, "mcp__", sizeof("mcp__") - 1);
    memcpy(result + 5, name, name_len + 1);
    return result;
}

/* Port of Python agent/anthropic_adapter.py:create_anthropic_message
 *
 * This function wraps the Python `anthropic` SDK's messages.create() /
 * messages.stream().get_final_message(). Since the actual SDK call
 * happens at the Python level, the C role is to:
 *
 * 1. Build the kwargs JSON that the Python bridge processes
 * 2. Dispatch to the provider_anthropic module which calls Python
 *
 * In the current architecture, this is a Python SDK operation.
 * The equivalent C-level message creation happens through:
 *   provider_anthropic.c -> provider_anthropic_create_message()
 */
void* cli_agent_anthropic_adapter_create_anthropic_message(void* p1, void* p2, void* p3, void* p4, void* p5)
{
    (void)p1; (void)p2; (void)p3; (void)p4; (void)p5;
    slermes_log(LOG_DEBUG, "anthropic_adapter",
               "create_anthropic_message: dispatches to provider_anthropic "
               "(Python SDK call - use provider_anthropic_create_message in C)");
    return NULL;
}

/* === merged from port_anthropic_adapter.c === */
/*
 * port_anthropic_adapter.c — Port of Python agent/anthropic_adapter.py
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

/* PoP: anthropic_is_opencode_endpoint @ agent/anthropic_endpoints.py:_is_opencode_endpoint */
/* Return true for OpenCode's Zen/Go relay (opencode.ai). Faithful delegation
 * to utils.base_url_host_matches (C: provider_base_url_host_matches, defined
 * in auxiliary_client_runtime.c). */
extern bool provider_base_url_host_matches(const char *base_url, const char *domain);
bool anthropic_is_opencode_endpoint(const char *base_url) {
    return provider_base_url_host_matches(base_url ? base_url : "", "opencode.ai");
}

/* Port of Python: _is_stream_unavailable_error */
bool anthropic_is_stream_unavailable_error(const char *error_msg) {
    if (!error_msg) return false;
    char *lower = strdup(error_msg);
    if (!lower) return false;
    for (char *p = lower; *p; p++) *p = tolower(*p);
    bool result = false;
    if (strstr(lower, "stream") && strstr(lower, "not supported")) {
        result = true;
    } else if (strstr(lower, "invokemodelwithresponsestream")) {
        /* Reuse the real Bedrock detector (message-based, same as Python). */
        extern int cli_agent_bedrock_adapter_is_streaming_access_denied_error(const char *error_msg);
        result = cli_agent_bedrock_adapter_is_streaming_access_denied_error(error_msg) != 0;
    }
    free(lower);
    return result;
}




/* === dissolved from ports_wrappers.c === */
/* PoP: agent_anthropic_adapter_u_get_slermes_oauth_file @ agent/anthropic_credentials.py:_get_slermes_oauth_file */
int agent_anthropic_adapter_u_get_slermes_oauth_file(const char *arg) {
    /* Python: get_slermes_home() / ".anthropic_oauth.json". */
    (void)arg;
    const char *hh = getenv("SLERMES_HOME");
    char base[1024];
    if (hh && *hh) snprintf(base, sizeof(base), "%s", hh);
    else snprintf(base, sizeof(base), "%s/.slermes", getenv("HOME") ? getenv("HOME") : ".");
    printf("%s/.anthropic_oauth.json\n", base);
    return 0;
}

/* PoP: agent_anthropic_adapter_u_safe_text @ agent/anthropic_adapter.py:_safe_text */
/* Faithful port: python
 *   text = "" if text is None else str(text)
 *   return text if text.strip() else _EMPTY_TEXT_PLACEHOLDER   # "(empty)"
 * Was: printed the value (or a wrong "…" placeholder) and returned 0, so
 * no caller could observe the result. Now returns an owned string
 * (free() by caller), mirroring the bedrock_adapter sibling port.
 * Numeric whitespace codes below (patch tool mangles escapes). */
char *agent_anthropic_adapter_u_safe_text(const char *arg) {
    const char *t = arg ? arg : "";
    const char *p = t;
    while (*p == 32 || *p == 9 || *p == 10 || *p == 13 || *p == 11 || *p == 12) p++;
    if (!*p) return strdup("(empty)");
    return strdup(t);
}

/* PoP: agent_anthropic_adapter_u_ensure_leading_user_turn @ agent/anthropic_message_convert.py:_ensure_leading_user_turn */
int agent_anthropic_adapter_u_ensure_leading_user_turn(const char *arg) {
    /* Python: prepend minimal user turn. Arg = "first_role\tprepended". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *role = arg;
    if (strcmp(role, "user") == 0) { printf("0\n"); return 0; }
    printf("1\n");
    return 0;
}
