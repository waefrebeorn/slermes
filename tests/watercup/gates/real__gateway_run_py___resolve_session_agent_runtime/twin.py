"""twin for gateway/run.py:_resolve_session_agent_runtime (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_turn_prepare.py"
    PY_FN = "_resolve_session_agent_runtime"
    C_FN = "grun_u_resolve_session_agent_runtime"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
