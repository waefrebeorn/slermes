"""twin for cron/jobs.py:compute_next_run."""
import json
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "compute_next_run"
    C_FN = "cronjobs_compute_next_run_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        tz = timezone(timedelta(seconds=fx.get("_off", 0)))
        fixed = datetime.fromtimestamp(fx.get("_now", 0), tz=timezone.utc).astimezone(tz)
        saved = mod._hermes_now
        try:
            mod._hermes_now = lambda: fixed
            r = self._fn(fx.get("schedule"), fx.get("last"), timezone=fx.get("tz"))
            return "none" if r is None else r
        finally:
            mod._hermes_now = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
