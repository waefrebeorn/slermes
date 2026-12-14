"""twin for cron/scheduler_delivery.py:_normalize_deliver_value -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler_delivery.py"
    PY_FN = "_normalize_deliver_value"
    C_FN = "scheduler_normalize_deliver_value"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
