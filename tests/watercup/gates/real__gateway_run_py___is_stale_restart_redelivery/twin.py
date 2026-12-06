"""twin for gateway/run.py:_is_stale_restart_redelivery (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_busy.py"
    PY_FN = "_is_stale_restart_redelivery"
    C_FN = "grun_u_is_stale_restart_redelivery"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
