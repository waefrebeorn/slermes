"""twin for cron/jobs.py:parse_schedule (core form).

Fixtures "SCHED|NOW_EPOCH|HERMES_OFF"; _hermes_now patched to a fixed
aware instant with the fixture offset.
"""
import json
from datetime import datetime, timedelta, timezone

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "parse_schedule"
    C_FN = "cronjobs_parse_schedule_core"

    def call(self, inp, inputs, idx=0):
        s1 = inp.rfind("|")
        s0 = inp.rfind("|", 0, s1)
        sched = inp[:s0]
        now_epoch = int(inp[s0 + 1:s1])
        off = int(inp[s1 + 1:])
        tz = timezone(timedelta(seconds=off))
        fixed_now = datetime.fromtimestamp(now_epoch, tz=timezone.utc).astimezone(tz)
        saved = self._mod._hermes_now
        self._mod._hermes_now = lambda: fixed_now
        try:
            result = self._fn(sched)
        except ValueError as e:
            msg = str(e)
            if "Invalid timestamp" in msg:
                kind = "timestamp"
            elif "after 'in '" in msg:
                kind = "in-duration"
            elif "Invalid duration" in msg:
                kind = "duration"
            elif "Invalid schedule" in msg:
                kind = "invalid"
            else:
                kind = "cron"
            return "raise:" + kind
        finally:
            self._mod._hermes_now = saved
        return "ok|" + json.dumps(result)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
