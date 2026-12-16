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


# Agent runtime post-tool hook ownership (port of agent/agent_runtime_helpers.py).
AGENT_RUNTIME_POST_HOOK_TOOL_NAMES = ("todo", "session_search", "memory", "clarify", "delegate_task")


def agent_runtime_owns_post_tool_hook(function_name: str) -> bool:
    """True when the tool name fires its own post-tool hook (skips the default)."""
    if not function_name:
        return False
    return function_name in AGENT_RUNTIME_POST_HOOK_TOOL_NAMES