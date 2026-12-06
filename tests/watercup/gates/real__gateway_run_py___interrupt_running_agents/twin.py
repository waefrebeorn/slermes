"""twin for gateway/run.py:_interrupt_running_agents (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_shutdown.py"
    PY_FN = "_interrupt_running_agents"
    C_FN = "_interrupt_running_agents"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
