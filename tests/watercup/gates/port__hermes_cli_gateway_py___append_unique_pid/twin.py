"""twin for hermes_cli/gateway.py:_append_unique_pid."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_append_unique_pid"
    C_FN = "pids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_getpid = _os.getpid
        try:
            _os.getpid = lambda: int(fx.get("self_pid") or 0)
            pids = list(fx.get("pids") or [])
            self._fn(pids, fx.get("pid"), set(fx.get("exclude") or []))
            return ",".join(str(p) for p in pids)
        finally:
            _os.getpid = saved_getpid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
