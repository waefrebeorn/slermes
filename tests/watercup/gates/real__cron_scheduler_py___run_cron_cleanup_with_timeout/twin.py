"""twin for cron/scheduler.py:_run_cron_cleanup_with_timeout."""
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
    PY_FN = "_run_cron_cleanup_with_timeout"
    C_FN = "_run_cron_cleanup_with_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        calls = []
        r = self._fn(lambda: calls.append(1), job_id="j1", label="cleanup", timeout_seconds=0)
        return "%s|%d" % (r, len(calls))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
