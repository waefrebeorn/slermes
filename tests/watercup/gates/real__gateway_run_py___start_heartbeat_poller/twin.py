"""twin for gateway/run.py:_start_heartbeat_poller (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_goals.py"
    PY_FN = "_start_heartbeat_poller"
    C_FN = "_start_heartbeat_poller"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
