"""twin for gateway/run.py:_snapshot_session_model_override (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_agent_cache.py"
    PY_FN = "_snapshot_session_model_override"
    C_FN = "_snapshot_session_model_override"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
