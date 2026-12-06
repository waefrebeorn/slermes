"""twin for gateway/run.py:_session_activity_for_stall (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_watchers.py"
    PY_FN = "_session_activity_for_stall"
    C_FN = "_session_activity_for_stall"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
