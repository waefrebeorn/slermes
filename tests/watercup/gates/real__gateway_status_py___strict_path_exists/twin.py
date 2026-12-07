"""twin for gateway/status.py:_strict_path_exists."""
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
    PY_FN = "_strict_path_exists"
    C_FN = "_strict_path_exists"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        mode = int(fx.get("mode") or 0)
        if mode == 1:
            p = td / "exists.txt"
            p.write_text("x")
        elif mode == 2:
            class _FakePath:
                def stat(self):
                    raise PermissionError("denied")
            p = _FakePath()
        else:
            p = td / "missing.txt"
        try:
            r = self._fn(p, fx.get("label") or "thing")
            return str(r)
        except RuntimeError:
            return "raise:RuntimeError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
