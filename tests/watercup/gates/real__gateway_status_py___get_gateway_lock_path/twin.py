"""twin for gateway/status.py:_get_gateway_lock_path."""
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
    PY_FN = "_get_gateway_lock_path"
    C_FN = "_get_gateway_lock_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_pid = mod._get_pid_path
        saved_home = mod._get_process_hermes_home
        try:
            mod._get_process_hermes_home = lambda: Path(fx.get("home") or "/home/u/.hermes")
            mod._get_pid_path = lambda: Path(fx.get("home") or "/home/u/.hermes") / "gateway.pid"
            arg = Path(fx["pid_path"]) if fx.get("pid_path") else None
            return str(self._fn(arg)).replace("\\", "/")
        finally:
            mod._get_pid_path = saved_pid
            mod._get_process_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
