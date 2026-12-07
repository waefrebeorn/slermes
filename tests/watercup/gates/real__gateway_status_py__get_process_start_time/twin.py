"""twin for gateway/status.py:get_process_start_time."""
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
    PY_FN = "get_process_start_time"
    C_FN = "get_process_start_time"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._get_process_start_time
        try:
            mod._get_process_start_time = lambda pid: fx.get("start")
            r = self._fn(int(fx.get("pid") or 4242))
            return str(r) if r is not None else "none"
        finally:
            mod._get_process_start_time = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
