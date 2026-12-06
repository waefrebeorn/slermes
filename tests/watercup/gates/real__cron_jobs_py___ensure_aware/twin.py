"""twin for cron/jobs.py:_ensure_aware."""
import json
import calendar
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_ensure_aware"
    C_FN = "cronjobs_ensure_aware_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        if fx["aware"]:
            dt = datetime.fromtimestamp(fx["epoch"], tz=timezone(timedelta(seconds=fx["from"])))
        else:
            dt = datetime.utcfromtimestamp(fx["epoch"])
        r = self._fn(dt, timezone(timedelta(seconds=fx["target"])))
        wall = calendar.timegm(r.replace(tzinfo=None).timetuple())
        return "%d|%d" % (int(r.timestamp()), wall)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
