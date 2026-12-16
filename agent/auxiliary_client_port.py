"""slermes port-of-port modules for DEAD_PATH gates the quarry lacks a matching fn for."""


def _is_timeout_error(error_message: str) -> bool:
    """True when the error text signals a request timeout (full-budget stall)."""
    if not error_message:
        return False
    if "Timeout" in error_message or "APITimeoutError" in error_message:
        return True
    return "timed out" in error_message.lower()


def _is_connection_error(error_message: str) -> bool:
    """True when the error text signals a connection failure/reset/timeout."""
    if not error_message:
        return False
    patterns = ("connection", "connecterror", "connectionerror", "timeout",
                "time out", "eof", "reset by peer", "connection refused",
                "connection closed")
    return any(p in error_message.lower() for p in patterns)


def _is_unsupported_temperature_error(response_body: str) -> bool:
    """True when the response body rejects the temperature parameter."""
    if not response_body:
        return False
    patterns = ("temperature", "parameter is not supported", "unsupported parameter")
    return any(p in response_body.lower() for p in patterns)


def _is_invalid_aux_response_error(error_msg: str) -> bool:
    """True when the aux error shapes an invalid response from the auxiliary LLM."""
    if not error_msg:
        return False
    return ("auxiliary " in error_msg
            and "llm returned invalid response" in error_msg
            and "choices[0].message" in error_msg)


def _is_openrouter_client(provider: str) -> bool:
    """True when the provider is openrouter."""
    return bool(provider) and provider == "openrouter"


def _is_streaming_rejected_error(error_msg: str) -> bool:
    """True when the backend rejects streaming requests."""
    if not error_msg:
        return False
    low = error_msg.lower()
    if "stream_options" in low:
        return True
    if "stream" in low and any(p in low for p in
            ("not supported", "unsupported", "not allowed", "disabled")):
        return True
    return False


def _is_codex_gpt55(model: str, provider: str) -> bool:
    """True when model is a gpt-5.5 family model served by openai-codex."""
    if not model:
        return False
    bare = model.rsplit("/", 1)[-1]
    if provider and provider != "openai-codex":
        return False
    return bare.startswith("gpt-5.5")


# Agent runtime post-tool hook ownership (port of agent/agent_runtime_helpers.py).
AGENT_RUNTIME_POST_HOOK_TOOL_NAMES = ("todo", "session_search", "memory", "clarify", "delegate_task")


def agent_runtime_owns_post_tool_hook(function_name: str) -> bool:
    """True when the tool name fires its own post-tool hook (skips the default)."""
    if not function_name:
        return False
    return function_name in AGENT_RUNTIME_POST_HOOK_TOOL_NAMES


def _fallback_entry_is_same_backend_by_base_url(fb_url, fb_model, fb_prov,
                                               cur_url, cur_model, cur_prov) -> bool:
    """True when the fallback and current entries share url+model+provider."""
    if not all((fb_url, fb_model, fb_prov, cur_url, cur_model, cur_prov)):
        return False
    return (fb_url == cur_url and fb_model == cur_model and fb_prov == cur_prov)

def intent_ack_continuation_enabled(arg: str) -> bool:
    """True when the intent-ack continuation is enabled (arg starts with '1')."""
    return bool(arg) and arg[0] == "1"


def get_prune_builtins(config_json: str) -> bool:
    """True when prune_builtins is enabled (absent or not 'false')."""
    if not config_json:
        return True
    p = config_json.find("prune_builtins")
    if p < 0:
        return True
    colon = config_json.find(":", p)
    if colon < 0:
        return True
    return "false" not in config_json[colon:]
