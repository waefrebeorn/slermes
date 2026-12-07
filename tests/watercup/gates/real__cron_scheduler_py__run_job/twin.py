"""twin for cron/scheduler.py:run_job."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "run_job"
    C_FN = "run_job"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "run_one_job", None)
        try:
            if saved is not None:
                mod.run_one_job = lambda job, **kw: "one-sentinel"
            r = self._fn(fx.get("job") or {"id": "j1"})
            return "paused" if r and len(r) > 3 and r[3] and "no_agent" in str(r[3]) else str(r)
        finally:
            if saved is not None:
                mod.run_one_job = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
