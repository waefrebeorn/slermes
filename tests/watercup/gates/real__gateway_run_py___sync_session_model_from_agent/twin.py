"""twin for gateway/run.py:_sync_session_model_from_agent (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_turn_prepare.py"
    PY_FN = "_sync_session_model_from_agent"
    C_FN = "grun_u_sync_session_model_from_agent"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
