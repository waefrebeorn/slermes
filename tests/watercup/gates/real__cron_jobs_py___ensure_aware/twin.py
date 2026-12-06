"""twin for cron/jobs.py:_ensure_aware (core form).

Fixtures "EPOCH|FROM_OFF|TARGET_OFF" ("-" = naive). Aware: instant is
EPOCH with offset FROM_OFF. Naive: EPOCH is wall seconds read as
system-local. Target is a fixed-offset tzinfo.
"""
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_ensure_aware"
    C_FN = "cronjobs_ensure_aware_core"

    def call(self, inp, inputs, idx=0):
        epoch_s, from_s, target_s = inp.split("|")
        target = timezone(timedelta(seconds=int(target_s)))
        if from_s == "-":
            wall = datetime.fromtimestamp(0, tz=timezone.utc).replace(tzinfo=None) + timedelta(seconds=int(epoch_s))
            result = self._fn(wall, target)
        else:
            src = timezone(timedelta(seconds=int(from_s)))
            aware = datetime.fromtimestamp(int(epoch_s), tz=timezone.utc).astimezone(src)
            result = self._fn(aware, target)
        return "%d|%d" % (int(result.timestamp()), int(result.replace(tzinfo=None).timestamp() - datetime(1970, 1, 1).timestamp()) if False else int((result.replace(tzinfo=None) - datetime(1970, 1, 1)).total_seconds()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
