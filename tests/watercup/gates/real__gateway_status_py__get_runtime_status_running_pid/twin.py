"""twin for gateway/status.py:get_runtime_status_running_pid."""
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
    PY_FN = "get_runtime_status_running_pid"
    C_FN = "get_runtime_status_running_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod.read_runtime_status
        try:
            mod.read_runtime_status = lambda path=None: ({"pid": fx.get("pid")} if fx.get("pid") is not None else None)
            r = self._fn()
            return str(r) if r is not None else "none"
        finally:
            mod.read_runtime_status = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
