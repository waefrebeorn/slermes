"""twin for gateway/run.py:_drain_active_agents (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_shutdown.py"
    PY_FN = "_drain_active_agents"
    C_FN = "_drain_active_agents"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
