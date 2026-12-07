"""twin for cron/lifecycle_guard.py:_references_at."""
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
    PY_FN = "_references_at"
    C_FN = "_references_at"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = list(self._fn(fx.get("segment") or ["echo"], int(fx.get("index") or 0), fx.get("cwd")))
        return "count:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
