"""twin for cron/lifecycle_guard.py:_read_script_for_scanning."""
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
    PY_FN = "_read_script_for_scanning"
    C_FN = "_read_script_for_scanning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("script_path") or "nope.sh")
        return "empty|%s" % (r[1] if r[1] else "None") if isinstance(r, tuple) and r[0] == "" else str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
