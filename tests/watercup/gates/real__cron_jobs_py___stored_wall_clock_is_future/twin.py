"""twin for cron/jobs.py:_stored_wall_clock_is_future (core form).

Fixtures "EPOCH1|OFF1|EPOCH2|OFF2" ("-" offset = naive).
"""
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


def _mk(epoch_s, off_s):
    epoch = int(epoch_s)
    if off_s == "-":
        return datetime.fromtimestamp(0, tz=timezone.utc).replace(tzinfo=None) + timedelta(seconds=epoch)
    return datetime.fromtimestamp(epoch, tz=timezone.utc).astimezone(timezone(timedelta(seconds=int(off_s))))


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_stored_wall_clock_is_future"
    C_FN = "cronjobs_stored_wall_clock_is_future_core"

    def call(self, inp, inputs, idx=0):
        e1, o1, e2, o2 = inp.split("|")
        result = self._fn(_mk(e1, o1), _mk(e2, o2))
        return "1" if result else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
