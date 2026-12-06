"""twin for hermes_cli/web_server.py:get_curator_status (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/status.py"
    PY_FN = "get_curator_status"
    C_FN = "get_curator_status"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
