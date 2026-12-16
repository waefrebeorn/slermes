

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
