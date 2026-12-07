"""twin for cron/lifecycle_guard.py:_iter_option_values."""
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
    PY_FN = "_iter_option_values"
    C_FN = "_iter_option_values"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        seg = fx.get("segment") or ["cmd", "--opt", "v1", "--opt=v2"]
        r = list(self._fn(seg, int(fx.get("start") or 0), fx.get("option") or "--opt"))
        return ",".join(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
