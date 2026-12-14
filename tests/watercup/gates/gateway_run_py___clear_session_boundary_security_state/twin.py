"""twin for gateway/run.py:_clear_session_boundary_security_state (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_agent_cache.py"
    PY_FN = "_clear_session_boundary_security_state"
    C_FN = "grun_u_clear_session_boundary_security_state"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
