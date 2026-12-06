"""twin for hermes_cli/web_server.py:_ws_close_reason (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_chat.py"
    PY_FN = "_ws_close_reason"
    C_FN = "ws_events_close_reason"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
