"""twin for cron/lifecycle_guard.py:_read_referenced_script."""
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
    PY_FN = "_read_referenced_script"
    C_FN = "_read_referenced_script"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        missing = Path(tempfile.mkdtemp()) / "nope.sh"
        try:
            r = self._fn(missing)
            return "%s|%s" % (r[0] if r and r[0] else "None", r[1]) if isinstance(r, tuple) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
