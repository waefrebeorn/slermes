"""twin for cron/scheduler.py:_preflight_check_provider_key (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_preflight.py"
    PY_FN = "_preflight_check_provider_key"
    C_FN = "sched_preflight_check_provider_key"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
