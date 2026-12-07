"""twin for gateway/status.py:_snapshot_gateway_children."""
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
    PY_FN = "_snapshot_gateway_children"
    C_FN = "_snapshot_gateway_children"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        psutil_stub = types.ModuleType("psutil")
        class _Child:
            def __init__(self, pid):
                self.pid = pid
        class _Proc:
            def __init__(self, pid):
                self.pid = pid
            def children(self, recursive=False):
                return [_Child(c) for c in (fx.get("children") or [])]
        psutil_stub.Process = _Proc
        saved_ps = sys.modules.get("psutil")
        saved_win = mod._IS_WINDOWS
        try:
            sys.modules["psutil"] = psutil_stub
            mod._IS_WINDOWS = bool(fx.get("is_windows"))
            r = self._fn(int(fx.get("pid") or 4242))
            return ",".join(str(c.pid) for c in r) if r else "none"
        finally:
            if saved_ps is None:
                sys.modules.pop("psutil", None)
            else:
                sys.modules["psutil"] = saved_ps
            mod._IS_WINDOWS = saved_win

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
