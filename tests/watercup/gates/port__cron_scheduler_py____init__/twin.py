"""twin for cron/scheduler.py:__init__."""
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
    PY_FN = "__init__"
    C_FN = "CronSchedulerRegistrationError.__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cause = RuntimeError("boom")
        err = self._mod.CronSchedulerRegistrationError(fx.get("job") or {"id": "j1"}, cause)
        return "%s|%s|%s" % (err.job.get("id"), err.cause is cause, "CronSchedulerRegistrationError" in type(err).__name__)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
