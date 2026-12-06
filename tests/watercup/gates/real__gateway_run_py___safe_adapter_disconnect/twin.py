"""twin for gateway/run.py:_safe_adapter_disconnect (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_adapters.py"
    PY_FN = "_safe_adapter_disconnect"
    C_FN = "grun_u_safe_adapter_disconnect"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
