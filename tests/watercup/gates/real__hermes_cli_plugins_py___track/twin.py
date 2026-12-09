"""twin for hermes_cli/plugins.py:_track (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/session_ingress_burst.py"
    PY_FN = "_track"
    C_FN = "_track"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
