"""twin for tools/mcp_tool.py:_handle_session_expired_and_retry (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/handlers.py"
    PY_FN = "_handle_session_expired_and_retry"
    C_FN = "mct_handle_session_expired_and_retry"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
