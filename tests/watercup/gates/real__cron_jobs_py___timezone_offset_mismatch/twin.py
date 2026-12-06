"""twin for cron/jobs.py:_timezone_offset_mismatch."""
import json
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_timezone_offset_mismatch"
    C_FN = "cronjobs_timezone_offset_mismatch_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        def mk(off, aware):
            return datetime.fromtimestamp(0, tz=timezone(timedelta(seconds=off))) if aware else datetime(1970, 1, 1)
        return "1" if self._fn(mk(fx["so"], fx["sa"]), mk(fx["co"], fx["ca"])) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
