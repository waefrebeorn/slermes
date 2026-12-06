"""twin for gateway/run.py:_schedule_secondary_profile_reconnect (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "gateway/run_adapters_recovery.py"
    PY_FN = "_schedule_secondary_profile_reconnect"
    C_FN = "grun_u_schedule_secondary_profile_reconnect"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
