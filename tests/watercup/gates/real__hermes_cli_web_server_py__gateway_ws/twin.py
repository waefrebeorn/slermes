"""twin for hermes_cli/web_server.py:gateway_ws (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/chat_ws.py"
    PY_FN = "gateway_ws"
    C_FN = "gateway_ws"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
