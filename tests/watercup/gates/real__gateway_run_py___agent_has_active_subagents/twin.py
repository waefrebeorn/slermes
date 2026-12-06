"""twin for gateway/run.py:_agent_has_active_subagents (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_busy.py"
    PY_FN = "_agent_has_active_subagents"
    C_FN = "grun_u_agent_has_active_subagents"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
