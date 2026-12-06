"""twin for gateway/run.py:_ephemeral_change_key (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_agent_cache.py"
    PY_FN = "_ephemeral_change_key"
    C_FN = "_ephemeral_change_key"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
