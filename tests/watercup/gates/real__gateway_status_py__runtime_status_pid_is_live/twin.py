"""twin for gateway/status.py:runtime_status_pid_is_live."""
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
    PY_FN = "runtime_status_pid_is_live"
    C_FN = "runtime_status_pid_is_live"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._live_pid_from_record
        try:
            mod._live_pid_from_record = lambda record: fx.get("live_pid")
            return "1" if self._fn(fx.get("record")) else "0"
        finally:
            mod._live_pid_from_record = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
