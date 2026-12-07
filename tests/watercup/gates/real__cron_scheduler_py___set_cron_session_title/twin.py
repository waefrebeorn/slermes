"""twin for cron/scheduler.py:_set_cron_session_title."""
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
    PY_FN = "_set_cron_session_title"
    C_FN = "_set_cron_session_title"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(None, fx.get("session_id") or "s1", fx.get("base_title") or "T")
        return "None" if r is None else "title"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
