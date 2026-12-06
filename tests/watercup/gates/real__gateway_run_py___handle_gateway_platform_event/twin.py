"""twin for gateway/run.py:_handle_gateway_platform_event (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_adapters.py"
    PY_FN = "_handle_gateway_platform_event"
    C_FN = "_handle_gateway_platform_event"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
