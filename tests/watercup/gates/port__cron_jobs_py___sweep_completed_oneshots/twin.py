"""twin for cron/jobs.py:_sweep_completed_oneshots."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_sweep_completed_oneshots"
    C_FN = "sweep_completed_oneshots_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._completed_oneshot_retention_days
        jobs = json.loads(json.dumps(fx.get("jobs", [])))
        removed_ids = set()
        try:
            mod._completed_oneshot_retention_days = lambda: fx.get("retention", 0)
            now = datetime.fromtimestamp(fx.get("now", 0), tz=timezone.utc)
            rem = self._fn(jobs, now, removed_ids=removed_ids)
            return ("1" if rem else "0") + "|" + json.dumps(jobs) + "|" + json.dumps(sorted(removed_ids))
        finally:
            mod._completed_oneshot_retention_days = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
