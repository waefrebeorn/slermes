"""twin for cron/lifecycle_guard.py:_sanitize_remote_script_text."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/lifecycle_guard.py"
    PY_FN = "_sanitize_remote_script_text"
    C_FN = "_sanitize_remote_script_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("text") or "hello")
        return "%s|%s" % (r[0] if r and r[0] else "None", r[1]) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
