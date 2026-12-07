"""twin for gateway/status.py:reap_gateway_children."""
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
    PY_FN = "reap_gateway_children"
    C_FN = "reap_gateway_children"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        psutil_stub = types.ModuleType("psutil")
        psutil_stub.STATUS_ZOMBIE = "zombie"
        class _Child:
            def __init__(self, spec):
                self._spec = spec
                self.pid = spec.get("pid")
            def is_running(self):
                return bool(self._spec.get("running", True))
            def status(self):
                return self._spec.get("status") or "running"
            def ppid(self):
                return self._spec.get("ppid")
            def terminate(self):
                pass
            def kill(self):
                pass
            def wait(self, timeout=None):
                return None
        psutil_stub.Process = _Child
        saved_ps = sys.modules.get("psutil")
        saved_win = mod._IS_WINDOWS
        children = [_Child(c) for c in (fx.get("children") or [])]
        try:
            sys.modules["psutil"] = psutil_stub
            mod._IS_WINDOWS = bool(fx.get("is_windows"))
            r = self._fn(children, parent_pid=int(fx.get("parent_pid") or 4242))
            return str(r)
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
