"""twin for cron/jobs.py:_classify_stale_cron_next_run (core form).

Fixtures "SCHED|RAW_EPOCH|RAW_OFF|EPOCH|OFF" ("-" = naive).
"""
import json
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


def _mk(epoch_s, off_s):
    epoch = int(epoch_s)
    if off_s == "-":
        return datetime.fromtimestamp(0, tz=timezone.utc).replace(tzinfo=None) + timedelta(seconds=epoch)
    return datetime.fromtimestamp(epoch, tz=timezone.utc).astimezone(timezone(timedelta(seconds=int(off_s))))


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_classify_stale_cron_next_run"
    C_FN = "cronjobs_classify_stale_core"

    def call(self, inp, inputs, idx=0):
        parts = inp.rsplit("|", 4)
        sched = json.loads(parts[0])
        raw = _mk(parts[1], parts[2])
        cur = _mk(parts[3], parts[4])
        return self._fn(sched, raw, cur)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
