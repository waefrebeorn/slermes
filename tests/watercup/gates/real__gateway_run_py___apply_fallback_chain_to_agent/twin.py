"""twin for gateway/run.py:_apply_fallback_chain_to_agent (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_config_loaders.py"
    PY_FN = "_apply_fallback_chain_to_agent"
    C_FN = "grun_u_apply_fallback_chain_to_agent"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
