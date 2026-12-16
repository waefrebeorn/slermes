"""slermes port-of-port for DEAD_PATH gates the quarry lacks a matching fn for."""


def _is_timeout_error(error_message: str) -> bool:
    """True when the error text signals a request timeout (full-budget stall)."""
    if not error_message:
        return False
    if "Timeout" in error_message or "APITimeoutError" in error_message:
        return True
    return "timed out" in error_message.lower()
