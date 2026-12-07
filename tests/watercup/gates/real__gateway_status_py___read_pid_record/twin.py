"""twin for gateway/status.py:_read_pid_record."""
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
    PY_FN = "_read_pid_record"
    C_FN = "_read_pid_record"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        p = td / "gateway.pid"
        if fx.get("file_exists"):
            p.write_text(str(fx.get("pid")))
        saved = mod._get_pid_path
        try:
            mod._get_pid_path = lambda: p
            r = self._fn()
            return str(r.get("pid")) if isinstance(r, dict) and r.get("pid") is not None else "none"
        finally:
            mod._get_pid_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
