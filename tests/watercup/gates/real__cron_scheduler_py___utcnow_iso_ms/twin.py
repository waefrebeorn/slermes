"""twin for cron/scheduler.py:_utcnow_iso_ms."""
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
    PY_FN = "_utcnow_iso_ms"
    C_FN = "_utcnow_iso_ms"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        s = self._fn()
        return "fmt" if s.endswith("Z") and "T" in s and "." in s else "bad:%s" % s

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
