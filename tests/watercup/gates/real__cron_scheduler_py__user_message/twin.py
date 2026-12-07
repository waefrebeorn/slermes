"""twin for cron/scheduler.py:user_message."""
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
    PY_FN = "user_message"
    C_FN = "user_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        err = self._mod.CronSchedulerRegistrationError(fx.get("job") or {"id": "j9", "name": "MyJob"}, RuntimeError("boom"))
        msg = err.user_message()
        return "named" if "MyJob" in msg else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
