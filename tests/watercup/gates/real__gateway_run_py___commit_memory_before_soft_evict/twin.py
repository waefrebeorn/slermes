"""twin for gateway/run.py:_commit_memory_before_soft_evict (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_agent_cache.py"
    PY_FN = "_commit_memory_before_soft_evict"
    C_FN = "grun_u_commit_memory_before_soft_evict"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
