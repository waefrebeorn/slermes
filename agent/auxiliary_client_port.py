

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
