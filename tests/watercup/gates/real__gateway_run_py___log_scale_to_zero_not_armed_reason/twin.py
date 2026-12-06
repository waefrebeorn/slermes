"""twin for gateway/run.py:_log_scale_to_zero_not_armed_reason (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_shutdown.py"
    PY_FN = "_log_scale_to_zero_not_armed_reason"
    C_FN = "grun_u_log_scale_to_zero_not_armed_reason"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
