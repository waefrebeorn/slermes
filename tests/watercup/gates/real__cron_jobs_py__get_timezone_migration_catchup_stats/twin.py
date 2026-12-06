"""twin for cron/jobs.py:get_timezone_migration_catchup_stats."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "get_timezone_migration_catchup_stats"
    C_FN = "cronjobs_timezone_migration_catchup_stats_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_count = mod._timezone_migration_catchups
        saved_recent = mod._timezone_migration_catchups_recent
        try:
            mod._timezone_migration_catchups = int(fx.get("count", 0))
            mod._timezone_migration_catchups_recent = list(fx.get("recent", []))
            return json.dumps(self._fn())
        finally:
            mod._timezone_migration_catchups = saved_count
            mod._timezone_migration_catchups_recent = saved_recent

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
