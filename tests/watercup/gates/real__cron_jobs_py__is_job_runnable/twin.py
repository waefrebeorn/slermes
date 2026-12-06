"""twin for cron/jobs.py:is_job_runnable."""
import json
import tempfile
import uuid
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "is_job_runnable"
    C_FN = "cronjobs_is_job_runnable"

    def call(self, inp, inputs, idx=0):
        return "1" if self._fn(json.loads(inp)) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
