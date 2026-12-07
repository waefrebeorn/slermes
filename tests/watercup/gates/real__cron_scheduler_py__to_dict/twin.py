"""twin for cron/scheduler.py:to_dict."""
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
    PY_FN = "to_dict"
    C_FN = "to_dict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        err = self._mod.CronSchedulerRegistrationError(fx.get("job") or {"id": "j9"}, RuntimeError("boom"))
        d = err.to_dict()
        return "%s|%s|%s" % (d.get("job_id"), d.get("job_saved"), d.get("scheduler_registered"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
