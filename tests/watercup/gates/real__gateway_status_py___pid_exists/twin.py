"""twin for gateway/status.py:_pid_exists."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_pid_exists"
    C_FN = "_pid_exists"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.pid_exists_stdlib
        try:
            mod.pid_exists_stdlib = lambda pid: bool(fx.get("exists"))
            return "1" if self._fn(int(fx.get("pid") or 0)) else "0"
        finally:
            mod.pid_exists_stdlib = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
