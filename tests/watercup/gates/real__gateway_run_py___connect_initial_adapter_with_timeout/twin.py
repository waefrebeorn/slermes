"""twin for gateway/run.py:_connect_initial_adapter_with_timeout (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_adapters.py"
    PY_FN = "_connect_initial_adapter_with_timeout"
    C_FN = "grun_u_connect_initial_adapter_with_timeout"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
