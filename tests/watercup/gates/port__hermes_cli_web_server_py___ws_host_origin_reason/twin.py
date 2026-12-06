"""twin for hermes_cli/web_server.py:_ws_host_origin_reason (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_chat.py"
    PY_FN = "_ws_host_origin_reason"
    C_FN = "ws_auth_host_origin_reason"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
