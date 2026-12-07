"""twin for cron/scheduler.py:_is_lock_contention_errno."""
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
    PY_FN = "_is_lock_contention_errno"
    C_FN = "_is_lock_contention_errno"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        err = OSError(int(fx.get("errno") or 0), "x")
        return str(self._fn(err))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
