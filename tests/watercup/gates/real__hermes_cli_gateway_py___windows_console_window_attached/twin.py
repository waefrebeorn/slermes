"""twin for hermes_cli/gateway.py:_windows_console_window_attached."""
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
    PY_FN = "_windows_console_window_attached"
    C_FN = "_windows_console_window_attached"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_win = mod.is_windows
        stub = types.ModuleType("ctypes")
        class _K32:
            pass
        k32 = _K32()
        if fx.get("raise_attr"):
            pass
        else:
            k32.GetConsoleWindow = lambda: 1234 if fx.get("has_window") else 0
        stub.windll = types.SimpleNamespace(kernel32=k32)
        saved_ct = sys.modules.get("ctypes")
        try:
            mod.is_windows = lambda: bool(fx.get("is_windows"))
            sys.modules["ctypes"] = stub
            r = self._fn()
            return "none" if r is None else str(r)
        finally:
            mod.is_windows = saved_win
            if saved_ct is None:
                sys.modules.pop("ctypes", None)
            else:
                sys.modules["ctypes"] = saved_ct

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
