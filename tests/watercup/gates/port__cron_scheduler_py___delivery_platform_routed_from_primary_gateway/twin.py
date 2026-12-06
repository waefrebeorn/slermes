"""twin for cron/scheduler.py:_delivery_platform_routed_from_primary_gateway (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_preflight.py"
    PY_FN = "_delivery_platform_routed_from_primary_gateway"
    C_FN = "_delivery_platform_routed_from_primary_gateway"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
