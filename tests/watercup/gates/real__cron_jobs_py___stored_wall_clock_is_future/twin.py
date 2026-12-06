"""twin for cron/jobs.py:_stored_wall_clock_is_future."""
import json
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_stored_wall_clock_is_future"
    C_FN = "cronjobs_stored_wall_clock_is_future_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def mk(epoch, off, aware):
            if aware:
                return datetime.fromtimestamp(epoch, tz=timezone(timedelta(seconds=off)))
            return datetime.utcfromtimestamp(epoch)
        return "1" if self._fn(mk(fx["se"], fx["so"], fx["sa"]), mk(fx["ce"], fx["co"], fx["ca"])) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
