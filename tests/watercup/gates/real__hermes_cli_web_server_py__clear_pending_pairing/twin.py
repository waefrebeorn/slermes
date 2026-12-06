"""twin for hermes_cli/web_server.py:clear_pending_pairing (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/ops.py"
    PY_FN = "clear_pending_pairing"
    C_FN = "clear_pending_pairing"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
