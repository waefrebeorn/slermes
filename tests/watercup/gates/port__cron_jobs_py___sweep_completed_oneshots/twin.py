"""twin for cron/jobs.py:_sweep_completed_oneshots (core form).

Fixtures "JOBS_JSON|NOW_EPOCH|RETENTION|HERMES_OFF"; patches
_completed_oneshot_retention_days and _parse_aware's hermes tz via a
fixed-offset _hermes_now so naive stamps attach the fixture offset.
"""
import json
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_sweep_completed_oneshots"
    C_FN = "sweep_completed_oneshots_core"

    def call(self, inp, inputs, idx=0):
        parts = inp.rsplit("|", 3)
        jobs_s, now_s, retention_s, off_s = parts
        jobs = json.loads(jobs_s)
        off = int(off_s)
        tz = timezone(timedelta(seconds=off))
        now = datetime.fromtimestamp(int(now_s), tz=timezone.utc).astimezone(tz)
        saved_ret = self._mod._completed_oneshot_retention_days
        saved_now = self._mod._hermes_now
        self._mod._completed_oneshot_retention_days = lambda: float(retention_s)
        self._mod._hermes_now = lambda: now
        removed_ids = set()
        try:
            removed = self._fn(jobs, now, removed_ids=removed_ids)
        finally:
            self._mod._completed_oneshot_retention_days = saved_ret
            self._mod._hermes_now = saved_now
        return "%d|%s|%s" % (1 if removed else 0, json.dumps(jobs), json.dumps(sorted(removed_ids)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
