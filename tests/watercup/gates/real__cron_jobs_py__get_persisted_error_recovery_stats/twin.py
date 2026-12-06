"""twin for cron/jobs.py:get_persisted_error_recovery_stats."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "get_persisted_error_recovery_stats"
    C_FN = "cronjobs_persisted_error_recovery_stats_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_count = mod._persisted_error_recoveries
        saved_recent = mod._persisted_error_recoveries_recent
        try:
            mod._persisted_error_recoveries = int(fx.get("count", 0))
            mod._persisted_error_recoveries_recent = list(fx.get("recent", []))
            return json.dumps(self._fn())
        finally:
            mod._persisted_error_recoveries = saved_count
            mod._persisted_error_recoveries_recent = saved_recent

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
